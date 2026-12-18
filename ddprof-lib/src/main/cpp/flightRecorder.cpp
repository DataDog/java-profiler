/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <assert.h>
#include <inttypes.h>
#include <dlfcn.h>
#include <memory>
#include <limits>

#include "buffers.h"
#include "callTraceHashTable.h"
#include "context.h"
#include "context_api.h"
#include "counters.h"
#include "nativeMem.h"
#include "dictionary.h"
#include "flightRecorder.inline.h"
#include "incbin.h"
#include "jfrMetadata.h"
#include "jniHelper.h"
#include "jvmSupport.inline.h"
#include "mallocArenaEvents.h"
#include "mallocInfo.h"
#include "os.h"
#include "profiler.h"
#include "referenceChainFrontier.h"
#include "signalSafety.h"
#include "rustDemangler.h"
#include "safeAccess.h"
#include "spinLock.h"
#include "unwindStats.h"
#include "symbols.h"
#include "threadFilter.h"
#include "threadState.h"
#include "tsc.h"
#include "hotspot/vmStructs.h"
#include <algorithm>
#include <arpa/inet.h>
#include <cxxabi.h>
#include <errno.h>
#include <fcntl.h>
#include <map>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/types.h>
#include <sys/utsname.h>
#include <vector>
#include <unistd.h>

static const char *const SETTING_RING[] = {NULL, "kernel", "user", "any"};
static const char *const SETTING_CSTACK[] = {NULL, "no", "fp", "dwarf", "lbr"};

// JVM spec SS4.7.3 caps a method's bytecode (code_length) at 65535 bytes (u2),
// so a well-formed LineNumberTable can never have more entries than that.
// Used to sanity-bound line_number_table_size before it drives the byte-count
// probed with SafeAccess::isReadableRange(): if GetLineNumberTable()
// returns a corrupted pointer for a stale jmethodID (see the TOCTOU race
// documented in fillJavaMethodInfo below), the paired out-param size is just
// as likely to be corrupted, and an implausible size should be rejected
// before it is trusted to compute a byte range.
static const jint MAX_LINE_NUMBER_TABLE_ENTRIES = 65535;

// Bytes, NUL included, that a JVMTI class signature or method name/signature
// may take: a 65535-byte (u2-length) symbol plus "L" and ";" in a class signature.
static const size_t MAX_JVMTI_NAME_BYTES = 65535 + 2 + 1;

// Compute a non-negative event duration from TSC timestamps.  Unsigned u64
// subtraction wraps to a near-2^64 value when end < start, which can happen if
// the thread migrates cores between the two TSC reads and the per-core counters
// are not perfectly synchronised.  Clamp such inversions to 0 so the emitted
// duration is never an absurd outlier.
static inline u64 safeDuration(u64 start_time, u64 end_time) {
  return end_time >= start_time ? end_time - start_time : 0;
}

SharedLineNumberTable::~SharedLineNumberTable() {
  // A JVMTI table is the buffer jvmti->GetLineNumberTable() itself returned
  // (see Lookup::fillJavaMethodInfo), not a copy -- freed here via
  // jvmti->Deallocate(), not plain free(). On HotSpot, JvmtiEnv
  // Allocate()/Deallocate() are os::malloc()/os::free(), which route through
  // native memory tracking; freeing with plain free() can result in crash
  // whenever -XX:NativeMemoryTracking is enabled, because native memory tracking
  // adds a header to malloc'd block. A table decoded from VM metadata
  // (ResolvedMethod) is our own malloc() and goes back to free().
  if (_table != nullptr) {
    if (_jvmti_allocated) {
      VM::jvmti()->Deallocate((unsigned char *)_table);
    } else {
      free(_table);
    }
    Counters::decrement(LINE_NUMBER_TABLES);
    // _size is the JVMTI entry count passed at construction (see
    // fillJavaMethodInfo), so the byte size matches the allocation.
    NativeMem::record(NM_LINE_TABLES, -(long long)((size_t)_size *
                                                   sizeof(jvmtiLineNumberEntry)));
  }
}
class ResolveMethodState {
public:
  volatile bool _framePushed;
  char* volatile _demangled;
  char* volatile _class_name;
  char* volatile _method_name;
  char* volatile _method_signature;
  // GetLineNumberTable()'s result. Tracked here for the same reason as the
  // strings above: it is assigned between sigsetjmp() and a possible
  // siglongjmp() out of a fault raised by a later JVMTI/JNI call in
  // fillJavaMethodInfo() (Thread.run/main's FindClass/GetMethodID/
  // CallBooleanMethod), and until then this local has no other owner.
  // release() frees it via jvmti->Deallocate() on that recovery path, and on
  // the "rejected as unreadable/erroring" path fillJavaMethodInfo() also
  // handles inline -- but never on the success path, where ownership passes
  // to mi->_line_number_table instead (also freed via jvmti->Deallocate(),
  // just later; see SharedLineNumberTable) and this field is nulled out.
  jvmtiLineNumberEntry* volatile _line_number_table;

  // Non-copyable
  ResolveMethodState(const ResolveMethodState&) = delete;
  ResolveMethodState& operator=(const ResolveMethodState&) = delete;

  ResolveMethodState();
  ~ResolveMethodState();
  void release();
};

ResolveMethodState::ResolveMethodState() :
  _framePushed(false), _demangled(nullptr), _class_name(nullptr), _method_name(nullptr),
  _method_signature(nullptr), _line_number_table(nullptr) {
}

ResolveMethodState::~ResolveMethodState() {
  release();
}

// Don't expect following JNI and JVMTI calls to fail, as they are public APIs
// of JVM
void ResolveMethodState::release() {
  if (_framePushed) {
    JNIEnv* jni = VM::jni();
    jni->PopLocalFrame(nullptr);
    _framePushed = false;
  }

  if (_demangled != nullptr) {
    free(_demangled);
    _demangled = nullptr;
  }
  jvmtiEnv* jvmti = VM::jvmti();
  if (_method_name != nullptr) {
    jvmti->Deallocate((unsigned char*)_method_name);
    _method_name = nullptr;
  }
  if (_method_signature != nullptr) {
    jvmti->Deallocate((unsigned char*)_method_signature);
    _method_signature = nullptr;
  }
  if (_class_name != nullptr) {
    jvmti->Deallocate((unsigned char*)_class_name);
    _class_name = nullptr;
  }
  if (_line_number_table != nullptr) {
    jvmti->Deallocate((unsigned char*)_line_number_table);
    _line_number_table = nullptr;
  }
}

void Lookup::fillNativeMethodInfo(MethodInfo *mi, const char *name,
                                  const char *lib_name, ResolveMethodState& state) {
  mi->_class = _classes->lookupDuringDump("", 0, Profiler::maxClassMapSize());
  // TODO return the library name once we figured out how to cooperate with the
  // backend
  //        if (lib_name == NULL) {
  //            mi->_class = _classes->lookup("");
  //        } else if (lib_name[0] == '[' && lib_name[1] != 0) {
  //            mi->_class = _classes->lookup(lib_name + 1, strlen(lib_name) -
  //            2);
  //        } else {
  //            mi->_class = _classes->lookup(lib_name);
  //        }

  mi->_modifiers = 0x100;
  mi->_line_number_table = nullptr;

  if (name[0] == '_' && name[1] == 'Z') {
    int status;

    state._demangled = abi::__cxa_demangle(name, NULL, NULL, &status);
    if (state._demangled != NULL) {
      cutArguments(state._demangled);
      mi->_sig = _symbols.lookupSignature("()L;");
      mi->_type = FRAME_CPP;

      // Rust legacy demangling
      if (RustDemangler::is_probably_rust_legacy(state._demangled)) {
        std::string rust_demangled = RustDemangler::demangle(state._demangled);
        mi->_name = _symbols.lookup(rust_demangled.c_str());
      } else {
        mi->_name = _symbols.lookup(state._demangled);
      }
      free(state._demangled);
      state._demangled = nullptr;
      return;
    }
  }

  size_t len = strlen(name);
  if (len >= 4 && strcmp(name + len - 4, "_[k]") == 0) {
    mi->_name = _symbols.lookup(name, len - 4);
    mi->_sig = _symbols.lookupSignature("(Lk;)L;");
    mi->_type = FRAME_KERNEL;
  } else {
    mi->_name = _symbols.lookup(name);
    mi->_sig = _symbols.lookupSignature("()L;");
    mi->_type = FRAME_NATIVE;
  }
}

void Lookup::fillRemoteFrameInfo(MethodInfo *mi, const RemoteFrameInfo *rfi) {
  // Store build-id in the class name field
  mi->_class = _classes->lookupDuringDump(rfi->build_id, strlen(rfi->build_id),
                                           Profiler::maxClassMapSize());

  // Store PC offset in hex format in the signature field
  char offset_hex[32];
  snprintf(offset_hex, sizeof(offset_hex), "0x%" PRIxPTR, rfi->pc_offset);
  mi->_sig = _symbols.lookupSignature(offset_hex);

  // Use same modifiers as regular native frames (0x100 = ACC_NATIVE for consistency)
  mi->_modifiers = 0x100;
  // Use FRAME_NATIVE_REMOTE type to indicate remote symbolication
  mi->_type = FRAME_NATIVE_REMOTE;
  mi->_line_number_table = nullptr;

  // Method name indicates need for remote symbolication
  mi->_name = _symbols.lookup("<remote>");
}

void Lookup::cutArguments(char *func) {
  char *p = strrchr(func, ')');
  if (p == NULL)
    return;

  int balance = 1;
  while (--p > func) {
    if (*p == '(' && --balance == 0) {
      *p = 0;
      return;
    } else if (*p == ')') {
      balance++;
    }
  }
}

bool Lookup::fillJavaMethodInfo(MethodInfo *mi, jmethodID method,
                                bool first_time, ResolveMethodState& state) {
  JNIEnv *jni = VM::jni();
  if (jni->PushLocalFrame(64) != 0) {
    return false;
  }
  state._framePushed = true;

  jvmtiEnv *jvmti = VM::jvmti();

  jvmtiPhase phase;
  jclass method_class = NULL;
  // invariant: these strings must remain null, or be assigned by JVMTI
  char* volatile &class_name = state._class_name;
  char* volatile &method_name = state._method_name;
  char* volatile &method_sig = state._method_signature;

  jint line_number_table_size = 0;
  jvmtiLineNumberEntry *line_number_table = NULL;


  jvmti->GetPhase(&phase);
  if ((phase & (JVMTI_PHASE_START | JVMTI_PHASE_LIVE)) != 0) {
    bool entry = false;
    bool readable = false;
    CounterId skip_reason = METHOD_RESOLVE_SKIPPED_JVMTI_ERROR;
    if (!VMMethod::check_jmethodID(method)) {
      skip_reason = METHOD_RESOLVE_SKIPPED_INVALID_ID;
    } else if (jvmti->GetMethodDeclaringClass(method, &method_class) != JVMTI_ERROR_NONE ||
               // GetMethodDeclaringClass may return a jclass wrapping a stale/garbage oop when the class was
               // unloaded between sample capture and dump (TOCTOU race with class unloading). Guard against
               // null handles before calling GetClassSignature.
               method_class == NULL) {
      skip_reason = METHOD_RESOLVE_SKIPPED_JVMTI_ERROR;
    } else if (VM::isOpenJ9() && method_class == reinterpret_cast<jclass>(-1)) {
      // On some older versions of J9, the JVMTI call to GetMethodDeclaringClass will return OK = 0, but when a
      // classloader is unloaded they free all JNIIDs. This means that anyone holding on to a jmethodID is
      // pointing to corrupt data and the behaviour is undefined.
      // The behaviour is adjusted so that when asgct() is used or if `-XX:+KeepJNIIDs` is specified,
      // when a classloader is unloaded, the jmethodIDs are not freed, but instead marked as -1.
      // The check below mitigates these crashes on J9.
      skip_reason = METHOD_RESOLVE_SKIPPED_INVALID_ID;
    } else if (jvmti->GetClassSignature(method_class, (char**)&class_name, NULL) != JVMTI_ERROR_NONE ||
               jvmti->GetMethodName(method, (char**)&method_name, (char**)&method_sig, NULL) != JVMTI_ERROR_NONE) {
      skip_reason = METHOD_RESOLVE_SKIPPED_JVMTI_ERROR;
    } else {
      // Crash telemetry shows strncmp and jvmti_Deallocate faulting on these
      // strings. NULL any that is not readable up to its NUL so the Deallocate
      // block at the end of this function skips it, accepting a small leak.
      auto probe = [&](char* volatile & ptr) -> bool {
        if (!SafeAccess::isReadableCString(ptr, MAX_JVMTI_NAME_BYTES)) {
          ptr = nullptr;
          return false;
        }
        return true;
      };
      // Non-short-circuit &: probe every pointer so that one bad pointer does not leak its siblings.
      readable = probe(class_name) & probe(method_name) & probe(method_sig);
      skip_reason = METHOD_RESOLVE_SKIPPED_UNREADABLE_NAME;
    }
    if (readable) {
      const size_t class_name_len = strnlen(class_name, MAX_JVMTI_NAME_BYTES);
      const char* normalized_class_name =
          class_name_len >= 2 ? class_name + 1 : "";
      const size_t normalized_class_name_len =
          class_name_len >= 2 ? class_name_len - 2 : 0;

      if (first_time) {
        jvmtiError line_table_error = jvmti->GetLineNumberTable(method, &line_number_table_size,
                                  &line_number_table);

        bool is_table_valid = (line_number_table_size >= 0 && line_number_table_size <= MAX_LINE_NUMBER_TABLE_ENTRIES);
        bool is_table_readable =  (line_number_table != nullptr && is_table_valid &&
                                   (line_number_table_size > 0 ?
                                    SafeAccess::isReadableRange(line_number_table, line_number_table_size * sizeof(jvmtiLineNumberEntry)) :
                                    SafeAccess::isReadable(line_number_table)));
        if (line_table_error != JVMTI_ERROR_NONE ||
            // On Hotspot, it returns a malloc'd pointer even table size = 0, but there is no point to keep it
            line_number_table_size == 0 ||
            // a corrupted table
            !is_table_valid ||
            !is_table_readable) {
            if (is_table_readable) {
              jvmti->Deallocate((unsigned char*)line_number_table);
            }

            // Only a genuinely corrupt/unreadable table output should count
            // here: JVMTI_ERROR_ABSENT_INFORMATION (compiled without debug
            // line info) and other non-success errors are ordinary, expected
            // outcomes with no table to speak of, not corruption -- counting
            // them would swamp this signal with normal methods and mask real
            // stale/corrupted-jmethodID failures.
            if (line_table_error == JVMTI_ERROR_NONE && (!is_table_valid || !is_table_readable)) {
              Counters::increment(LINE_NUMBER_TABLE_UNREADABLE);
            }
            line_number_table = nullptr;
            line_number_table_size = 0;
        }
        // Mirror into state immediately, before anything else in this
        // function runs: a later JVMTI/JNI call below (Thread.run/main's
        // FindClass/GetMethodID/CallBooleanMethod, or this function's own
        // trailing Deallocate() further down) can fault and siglongjmp out
        // before line_number_table is otherwise handled, and this local
        // variable is not tracked by anything the landing pad can see.
        // state.release() is what frees it on that recovery path.
        state._line_number_table = line_number_table;
      }

      // Check if the frame is Thread.run or inherits from it
      if (strncmp(method_name, "run", 4) == 0 &&
          strncmp(method_sig, "()V", 3) == 0) {
        jclass Thread_class = jni->FindClass("java/lang/Thread");
        jclass Class_class = jni->FindClass("java/lang/Class");
        if (Thread_class != nullptr && Class_class != nullptr) {
          jmethodID isAssignableFrom =
              jni->GetMethodID(Class_class, "isAssignableFrom", "(Ljava/lang/Class;)Z");
          if (isAssignableFrom != nullptr) {
            entry = jni->CallBooleanMethod(Thread_class, isAssignableFrom, method_class);
            if (jniExceptionCheck(jni)) {
              entry = false;
            }
          }
        }
        // Clear any exceptions from the reflection calls above
        jniExceptionCheck(jni);
      } else if (strncmp(method_name, "main", 5) == 0 &&
                 strncmp(method_sig, "([Ljava/lang/String;)V", 22) == 0) {
        // public static void main(String[] args) - 'public static' translates
        // to modifier bits 0 and 3, hence check for '9'
        entry = true;
      }

      bool hidden = false;
      bool authoritative = false;
      if (normalized_class_name_len > 0 && normalized_class_name[0] != '[') {
        authoritative = JVMSupport::tryIsHiddenClass(jni, method_class, &hidden);
        if (!authoritative) {
          hidden = JVMSupport::isHiddenClassName(normalized_class_name,
                                                 normalized_class_name_len);
        }
      }
      mi->_hidden = hidden;
      fillJavaMethodNames(mi, normalized_class_name, normalized_class_name_len,
                          method_name, method_sig, hidden, authoritative);
    } else {
      Counters::increment(JMETHODID_SKIPPED);
      Counters::increment(skip_reason);
      mi->_class = _classes->lookupDuringDump("", 0, Profiler::maxClassMapSize());
      mi->_name = _symbols.lookup("<unloaded>");
      mi->_sig = _symbols.lookupSignature("()L;");
      mi->_unloaded = true;
    }

    mi->_type = FRAME_INTERPRETED;
    mi->_is_entry = entry;
    // Only touch mi->_line_number_table when a table was actually fetched
    // this call (first_time, and GetLineNumberTable succeeded with a
    // readable result -- see above). Every other call leaves
    // line_number_table/line_number_table_size at their initial NULL/0,
    // and mi->_key persists across chunks while only _mark gets cleared, so
    // a re-fill of an already-known method must not clobber the real table
    // fetched on its first chunk with an empty one.
    if (line_number_table != nullptr) {
      mi->_line_number_table = std::make_shared<SharedLineNumberTable>(
                  line_number_table_size, line_number_table);
      // Increment counter for tracking live line number tables
      Counters::increment(LINE_NUMBER_TABLES);
      NativeMem::record(NM_LINE_TABLES, (long long)((size_t)line_number_table_size * sizeof(jvmtiLineNumberEntry)));
      state._line_number_table = nullptr;
    }
    return true;
  }
  // Phase is neither START nor LIVE (e.g. a record-on-shutdown dump after the
  // JVM has moved into JVMTI_PHASE_DEAD): none of mi's fields were touched
  // above, unlike the "readable == false" case inside the branch above (which
  // still fills mi with the deliberate "<unloaded>" sentinel and returns true
  // via the return above).
  return false;
}

void Lookup::recordClassHidden(u32 class_id, const char *stored_name,
                               size_t stored_name_len, bool hidden,
                               bool authoritative) {
  if (!authoritative) {
    return;
  }
  recordClassHidden(class_id, hidden,
                    JVMSupport::isHiddenClassName(stored_name, stored_name_len));
}

void Lookup::recordClassHidden(u32 class_id, bool hidden, bool name_hidden) {
  if (_class_hidden == nullptr || class_id == 0) {
    return;
  }
  if (hidden != name_hidden) {
    _class_hidden->set(class_id, hidden);
  } else {
    // Last verdict wins: an id can be re-interned by a later class of the
    // same name (unload + reload), and a stale disagreeing entry would pin
    // the new class's Class.hidden to the old verdict for the recording.
    _class_hidden->erase(class_id);
  }
}

bool Lookup::isClassHidden(u32 class_id, const char *name) const {
  if (_class_hidden != nullptr && !_class_hidden->empty()) {
    bool override_value = false;
    if (_class_hidden->find(class_id, &override_value)) {
      return override_value;
    }
  }
  return JVMSupport::isHiddenClassName(name, strlen(name));
}

void Lookup::fillJavaMethodNames(MethodInfo *mi, const char *class_name,
                                 size_t class_name_len, const char *method_name,
                                 const char *method_sig, bool hidden,
                                 bool authoritative) {
  const char *stored_name = class_name;
  size_t stored_name_len = class_name_len;
  u32 method_name_id;
  // maybe we should store the lookups below in initialisation-time
  // constants...
  if (has_prefix_n(class_name, class_name_len,
                   "jdk/internal/reflect/GeneratedConstructorAccessor")) {
    static constexpr char kName[] = "jdk/internal/reflect/GeneratedConstructorAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
    method_name_id =
        _symbols.lookup("Object "
                        "jdk.internal.reflect.GeneratedConstructorAccessor."
                        "newInstance(Object[])");
  } else if (has_prefix_n(class_name, class_name_len,
                          "sun/reflect/GeneratedConstructorAccessor")) {
    static constexpr char kName[] = "sun/reflect/GeneratedConstructorAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
    method_name_id = _symbols.lookup(
        "Object "
        "sun.reflect.GeneratedConstructorAccessor.newInstance(Object[])");
  } else if (has_prefix_n(class_name, class_name_len,
                          "jdk/internal/reflect/GeneratedMethodAccessor")) {
    static constexpr char kName[] = "jdk/internal/reflect/GeneratedMethodAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
    method_name_id =
        _symbols.lookup("Object "
                        "jdk.internal.reflect.GeneratedMethodAccessor."
                        "invoke(Object, Object[])");
  } else if (has_prefix_n(class_name, class_name_len,
                          "sun/reflect/GeneratedMethodAccessor")) {
    static constexpr char kName[] = "sun/reflect/GeneratedMethodAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
    method_name_id = _symbols.lookup(
        "Object sun.reflect.GeneratedMethodAccessor.invoke(Object, "
        "Object[])");
  } else if (has_prefix_n(class_name, class_name_len,
                          "java/lang/invoke/LambdaForm$")) {
    const size_t lambdaFormPrefixLength =
        strlen("java/lang/invoke/LambdaForm$");
    const char *suffix = class_name + lambdaFormPrefixLength;
    const size_t suffix_len = class_name_len - lambdaFormPrefixLength;
    // we want to normalise to java/lang/invoke/LambdaForm$MH,
    // java/lang/invoke/LambdaForm$DMH, java/lang/invoke/LambdaForm$BMH,
    if (has_prefix_n(suffix, suffix_len, "MH")) {
      static constexpr char kName[] = "java/lang/invoke/LambdaForm$MH";
      stored_name = kName;
      stored_name_len = sizeof(kName) - 1;
    } else if (has_prefix_n(suffix, suffix_len, "BMH")) {
      static constexpr char kName[] = "java/lang/invoke/LambdaForm$BMH";
      stored_name = kName;
      stored_name_len = sizeof(kName) - 1;
    } else if (has_prefix_n(suffix, suffix_len, "DMH")) {
      static constexpr char kName[] = "java/lang/invoke/LambdaForm$DMH";
      stored_name = kName;
      stored_name_len = sizeof(kName) - 1;
    }
    method_name_id = _symbols.lookup(method_name);
  } else {
    method_name_id = _symbols.lookup(method_name);
  }

  u32 class_name_id = _classes->lookupDuringDump(
      stored_name, stored_name_len, Profiler::maxClassMapSize());
  recordClassHidden(class_name_id, stored_name, stored_name_len, hidden, authoritative);

  mi->_class = class_name_id;
  mi->_name = method_name_id;
  mi->_sig = _symbols.lookupSignature(method_sig);
}

void Lookup::fillJavaMethodInfo(MethodInfo *mi, ResolvedMethod &resolved) {
  const char *class_name = resolved.klassName();
  const char *method_name = resolved.methodName();
  const char *method_sig = resolved.methodSignature();

  bool hidden = resolved.isHiddenClass();
  mi->_hidden = hidden;
  fillJavaMethodNames(mi, class_name, strlen(class_name), method_name, method_sig,
                      hidden, resolved.hasAuthoritativeHiddenClass());
  mi->_type = FRAME_INTERPRETED;
  // Same entry-frame rules as the jmethodID path: Thread.run (or an override
  // in a Thread subclass), or public static void main(String[]).
  mi->_is_entry = resolved.isThreadRun() ||
                  (strcmp(method_name, "main") == 0 &&
                   strcmp(method_sig, "([Ljava/lang/String;)V") == 0);

  // Raw rows are refilled at their first use in every chunk (see
  // fillRawMethod()), so the table is replaced each time rather than kept
  // from the first fill as on the jmethodID path.
  if (resolved.lineNumberTable() != nullptr) {
    int size = resolved.lineNumberTableSize();
    // Built before ownership moves: `resolved` keeps the table until the
    // shared_ptr owns it, so no exit path leaves it unowned.
    auto table = std::make_shared<SharedLineNumberTable>(
        size, const_cast<jvmtiLineNumberEntry *>(resolved.lineNumberTable()),
        false /* malloc'd */);
    resolved.takeLineNumberTable(&size);
    mi->_line_number_table = std::move(table);
    Counters::increment(LINE_NUMBER_TABLES);
    NativeMem::record(NM_LINE_TABLES, (long long)((size_t)size * sizeof(jvmtiLineNumberEntry)));
  } else {
    mi->_line_number_table = nullptr;
  }
}

bool Lookup::resolveVTableReceiver(VMSymbol *sym, char *buf, size_t bufsize,
                                    u32 *out_class_id, bool normalize_hidden,
                                    bool *out_hidden) {
  if (sym == nullptr || !SafeAccess::isReadable(sym)) {
    return false;
  }
  // Read the 4-byte word containing the u2 length field. In all HotSpot
  // versions we support the length is at offset 0 of Symbol; we still go
  // through VMStructs in case that ever changes. The low 16 bits hold the
  // length on little-endian targets (all supported platforms).
  int32_t *len_word_addr =
      (int32_t *)((char *)sym + VMSymbol::lengthOffset());
  int32_t w1 = SafeAccess::safeFetch32(len_word_addr, -1);
  int32_t w2 = SafeAccess::safeFetch32(len_word_addr, 0);
  if (w1 == -1 && w2 == 0) {
    return false;
  }
  unsigned len = (unsigned)(w1 & 0xFFFF);
  // Bounds: a usable internal class name needs at least 1 byte (single-char
  // descriptors like "B"/"C" for primitives never appear as vtable receivers
  // because primitives can't be receivers of virtual or interface dispatch).
  // Upper bound is the caller-provided buffer; class names above this length
  // are dropped — operators see VTABLE_RECEIVER_RESOLVE_FAILED rise.
  if (len == 0 || len > bufsize) {
    return false;
  }
  const void *body = (const char *)sym + VMSymbol::bodyOffset();
  if (!SafeAccess::safeCopy(buf, body, len)) {
    return false;
  }
  // Reject anything that doesn't look like a JVM internal class name.
  // Valid bytes for slash-separated internal names: '/', '$', '[', ';', '_',
  // alnum. Rejecting reduces — but does not eliminate — the case where the
  // Symbol slot was reused for unrelated data that happens to be printable.
  for (unsigned i = 0; i < len; i++) {
    unsigned char c = (unsigned char)buf[i];
    if (c < 0x20 || c >= 0x7F) {
      return false;
    }
  }
  // Normalize JDK 15+ hidden-class "+0x<hex>" to JVMTI's ".0x<hex>" before
  // interning so receiver entries share the same class ID and hidden status as
  // ordinary method frames. `normalize_hidden` is the caller's verdict: the
  // authoritative hidden state, or unknown on JDK 24+ where the name shape is
  // the only signal (see resolveVTableReceiverCached); ordinary and 15-23
  // unknown receivers keep their raw names, since renaming an ordinary class
  // would corrupt it and break its join with the JVMTI-sourced class record.
  if (normalize_hidden && VM::hotspot_version() >= 15) {
    JVMSupport::normalizeHiddenClassName(buf, len);
  }
  // Apply synthetic-accessor/LambdaForm normalisation so that the many
  // distinct names HotSpot generates for these families (..Accessor1234,
  // LambdaForm$MH/0x...) collapse to one bucket each in the JFR class pool.
  // Folding the normalisation inside resolveVTableReceiver keeps the call
  // site in resolveMethod minimal and ensures the cache stores normalised
  // class ids (so MethodMap deduplication works for these families too).
  const char *stored_name = buf;
  size_t stored_name_len = len;
  if (has_prefix_n(buf, len,
                   "jdk/internal/reflect/GeneratedConstructorAccessor")) {
    static const char kName[] = "jdk/internal/reflect/GeneratedConstructorAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
  } else if (has_prefix_n(buf, len, "sun/reflect/GeneratedConstructorAccessor")) {
    static const char kName[] = "sun/reflect/GeneratedConstructorAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
  } else if (has_prefix_n(buf, len,
                          "jdk/internal/reflect/GeneratedMethodAccessor")) {
    static const char kName[] = "jdk/internal/reflect/GeneratedMethodAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
  } else if (has_prefix_n(buf, len, "sun/reflect/GeneratedMethodAccessor")) {
    static const char kName[] = "sun/reflect/GeneratedMethodAccessor";
    stored_name = kName;
    stored_name_len = sizeof(kName) - 1;
  } else if (has_prefix_n(buf, len, "java/lang/invoke/LambdaForm$")) {
    size_t prefix_len = strlen("java/lang/invoke/LambdaForm$");
    const char *suffix = buf + prefix_len;
    size_t suffix_len = len - prefix_len;
    if (suffix_len >= 2 && suffix[0] == 'M' && suffix[1] == 'H') {
      static const char kName[] = "java/lang/invoke/LambdaForm$MH";
      stored_name = kName;
      stored_name_len = sizeof(kName) - 1;
    } else if (suffix_len >= 3 && suffix[0] == 'B' && suffix[1] == 'M' &&
               suffix[2] == 'H') {
      static const char kName[] = "java/lang/invoke/LambdaForm$BMH";
      stored_name = kName;
      stored_name_len = sizeof(kName) - 1;
    } else if (suffix_len >= 3 && suffix[0] == 'D' && suffix[1] == 'M' &&
               suffix[2] == 'H') {
      static const char kName[] = "java/lang/invoke/LambdaForm$DMH";
      stored_name = kName;
      stored_name_len = sizeof(kName) - 1;
    }
  }
  // lookupDuringDump (not lookup) because this runs inside writeCpool, after
  // rotate(): standby holds the pre-rotate snapshot that writeClasses() will
  // serialize.  Plain lookup() would insert into the new active only, leaving
  // the stack frame's class_id absent from this chunk's class pool.
  // (Plain lookup() remains correct for non-dump callers — e.g. Profiler::
  // lookupClass on JVM threads — where the next rotate() will propagate.)
  *out_class_id = _classes->lookupDuringDump(stored_name, stored_name_len,
                                             Profiler::maxClassMapSize());
  *out_hidden = JVMSupport::isHiddenClassName(stored_name, stored_name_len);
  return true;
}

Lookup::VTableReceiverEntry Lookup::resolveVTableReceiverCached(void *sym, jint bci) {
  auto cached = _vtable_receiver_cache.find(sym);
  if (cached != _vtable_receiver_cache.end()) {
    if (bci == BCI_VTABLE_RECEIVER || !cached->second.resolved ||
        cached->second.canonical_for_verdict == bci) {
      // Unknown state, sentinel, or the class id already reflects this
      // verdict's normalization: reuse the entry untouched.
      return cached->second;
    }
    // A later sample of the same Symbol can carry a fresher verdict (flags
    // readable where an earlier capture raced an unload). Re-resolve with
    // the verdict's normalization: a confirmed-hidden verdict must join the
    // ordinary method frames of the same class under the canonical ".0x"
    // name, not the raw "+0x" one the unknown state interned. Method rows
    // are never mutated here: the key includes the class id and the hidden
    // bit, so an authoritative frame keys its own row, and a shared row
    // (class dictionary full, or a Symbol address reused by another class)
    // can never be re-attributed.
    char canon_buf[4096];
    VTableReceiverEntry refreshed = cached->second;
    refreshed.verdict = bci;
    if (resolveVTableReceiver((VMSymbol *)sym, canon_buf, sizeof(canon_buf),
                              &refreshed.class_id,
                              /*normalize_hidden=*/bci == BCI_VTABLE_RECEIVER_HIDDEN,
                              &refreshed.hidden)) {
      refreshed.canonical_for_verdict = bci;
      recordClassHidden(refreshed.class_id, bci == BCI_VTABLE_RECEIVER_HIDDEN,
                        refreshed.hidden);
      cached->second = refreshed;
    } else {
      // Re-resolution failed (Symbol freed between samples): keep the old
      // class id and its normalization so a later hit can retry, but record
      // the verdict itself and its hidden bit against the stored class so
      // later unknown frames use the freshest verdict available.
      cached->second.verdict = bci;
      recordClassHidden(cached->second.class_id, bci == BCI_VTABLE_RECEIVER_HIDDEN,
                        cached->second.hidden);
    }
    return cached->second;
  }
  // Stack buffer sized to fit virtually every real class name. HotSpot
  // Symbol length is u2 (max 65535); names beyond 4096 bytes are rare
  // (deeply nested LambdaForm signatures, large CGLIB proxies) and are
  // recorded as resolve failures via the sentinel below.
  char buf[4096];
  VTableReceiverEntry entry{0, false, false, BCI_VTABLE_RECEIVER, BCI_VTABLE_RECEIVER};
  // Rename "+0x" to ".0x" for the authoritative HIDDEN state, and for the
  // UNKNOWN state on JDK 24+ where the access flag is not exported and the
  // name shape is the only signal (matching readMethod and the JVMTI class
  // pass, so hidden receivers join their class records); a legal ordinary
  // "+0x" name there is renamed too — the accepted trade-off. Ordinary and
  // 15-23-unknown receivers keep their raw names.
  if (!resolveVTableReceiver((VMSymbol *)sym, buf, sizeof(buf), &entry.class_id,
                             /*normalize_hidden=*/bci == BCI_VTABLE_RECEIVER_HIDDEN ||
                                 (bci == BCI_VTABLE_RECEIVER && VM::hotspot_version() >= 24),
                             &entry.hidden)) {
    Counters::increment(VTABLE_RECEIVER_RESOLVE_FAILED);
    // Explicit sentinel so JFR renders an obvious "we couldn't read it"
    // marker instead of an empty class name (which is indistinguishable
    // from a parser/encoder error downstream).
    static const char kName[] = "<unresolved_vtable_receiver>";
    entry.class_id = _classes->lookupDuringDump(kName, sizeof(kName) - 1, Profiler::maxClassMapSize());
    entry.hidden = false;
  } else {
    // Success marks the entry resolved even for the unknown verdict: the
    // class id names a real class, so a later authoritative verdict on a
    // cache hit must be able to record the override.
    entry.resolved = true;
    entry.canonical_for_verdict = bci;
    if (bci != BCI_VTABLE_RECEIVER) {
      entry.verdict = bci;
      // The capture's verdict is authoritative for the class record too: an
      // ordinary receiver named e.g. app/123 would otherwise leave
      // writeClasses() to flag Class.hidden from the numeric-suffix heuristic
      // while Method.hidden is false. The unknown state has no verdict and
      // keeps the class pool's name heuristic.
      recordClassHidden(entry.class_id, bci == BCI_VTABLE_RECEIVER_HIDDEN,
                        entry.hidden);
    }
  }
  _vtable_receiver_cache[sym] = entry;
  return entry;
}

static const char *const UNKNOWN_METHOD_NAME = "unknown";

// _mark doubles as "already filled in for this chunk" (writeMethods() clears it
// after serializing), exactly as it does for a MethodMap row.
MethodInfo *Lookup::unknownMethod() {
  if (!_unknown_method._mark) {
    ResolveMethodState state;
    _unknown_method._key = _method_map->unknownMethodId();
    fillNativeMethodInfo(&_unknown_method, UNKNOWN_METHOD_NAME, nullptr, state);
    _unknown_method._mark = true; // last; see the note in fillMethod()
  }
  return &_unknown_method;
}

void Lookup::countUnresolvedFrame(const MethodInfo *mi) const {
  if (mi == &_unknown_method) {
    Counters::increment(METHOD_RESOLVE_FRAMES_UNKNOWN);
  } else if (mi->_unloaded) {
    Counters::increment(METHOD_RESOLVE_FRAMES_UNLOADED);
  }
}

unsigned long Lookup::methodKey(const ASGCT_CallFrame &frame,
                                jmethodID method_id, jint bci,
                                u32 vtable_class_id, bool vtable_hidden) {
  // A null method_id never reaches here -- both callers divert it to
  // unknownMethod(), which is not a map entry and so has no key.
  assert(method_id != nullptr);
  if (bci == BCI_ERROR || bci == BCI_NATIVE_FRAME) {
    return MethodMap::makeKey(frame.native_function_name);
  }
  if (bci == BCI_NATIVE_FRAME_REMOTE) {
    return MethodMap::makeKey(frame.packed_remote_frame);
  }
  if (isVTableReceiverBci(bci)) {
    // The hidden bit splits a hidden and an ordinary receiver that resolve to
    // the same class entry (the unresolved sentinel, or a class id reached
    // under both verdicts) into two rows, so Method.hidden never flips on
    // whichever filled first.
    return MethodMap::makeVTableReceiverKey(vtable_class_id, vtable_hidden);
  }
  [[maybe_unused]] FrameTypeId frame_type = FrameType::decode(bci);
  assert(frame_type == FRAME_INTERPRETED || frame_type == FRAME_JIT_COMPILED ||
         frame_type == FRAME_INLINED || frame_type == FRAME_C1_COMPILED ||
         VM::isOpenJ9()); // OpenJ9 may have bugs that produce invalid frame types
  return MethodMap::makeKey(method_id);
}


MethodInfo *Lookup::resolveMethod(ASGCT_CallFrame &frame) {
  jint bci = frame.bci;
  jmethodID method_id = frame.method_id;

  // HotSpot's VM stack walker uses this sentinel when it could not validate a
  // Method*. It is not a JNI/JVMTI jmethodID and must never reach
  // fillJavaMethodInfo(). Keep the frame structurally intact, but serialize it
  // as the shared unknown method.
  if (VM::isHotspot() && method_id == JMETHODID_NOT_WALKABLE) {
    method_id = nullptr;
  }
  // Fill the shared "unknown" row *before* arming. The recovery branch below
  // runs with protection already disarmed, so it must not allocate -- a second
  // fault there would be unrecoverable -- and filling the row does allocate
  // (symbol/class dictionary inserts). Once filled it stays filled for the rest
  // of the chunk, so this costs one flag test per call after the first.
  MethodInfo* unknown_method = unknownMethod();

  // Nothing to symbolicate and nothing that can fault, so no protection is
  // armed for this case at all.
  if (method_id == nullptr) {
    return unknown_method;
  }

  // Raw Method* frames take their own path: resolution makes JNI calls (it
  // collects the dump's pinned classes on first use and takes the registry
  // mutex), so it must not run under fillMethod()'s landing pad, and it
  // installs its own around the metadata reads.
  if (FrameType::isRawPointer(bci)) {
    return fillRawMethod(frame);
  }

  // Fast path, deliberately unprotected. For anything but a
  // BCI_VTABLE_RECEIVER* frame, methodKey() reads no VM metadata (see its
  // comment) and an already-marked row needs no symbolication -- there is
  // nothing here that can fault, hence nothing to recover from. Worth
  // special-casing because it is the common case once a chunk is warm, and
  // arming the protection below is not free: it reads the signal mask
  // (sigsetjmp, or JmpCtxScope on macOS), a syscall on a loop that runs once
  // per frame per trace.
  if (!isVTableReceiverBci(bci)) {
    MethodMap::iterator it = _method_map->find(methodKey(frame, method_id, bci, 0, false));
    if (it != _method_map->end() && it->second._mark) {
      return &it->second;
    }
  }

  // Slow path: symbolication reads VM metadata that a concurrent class unload
  // may already have freed, so wrap it in a siglongjmp window that
  // Profiler::checkFault() jumps back through on SIGSEGV/SIGBUS.
  //
  // Runs on the dump thread (finishChunk), never in a signal handler, so
  // initCurrentThreadSignalSafe() can only fail on OOM.
  ProfiledThread *prof_thread = ProfiledThread::initCurrentThreadSignalSafe();
  if (prof_thread == nullptr) {
    Counters::increment(METHOD_RESOLUTION_DROPPED_TLS);
    return unknown_method;
  }

  return fillMethod(frame, method_id, bci, prof_thread);
}

MethodInfo *Lookup::fillRawMethod(const ASGCT_CallFrame &frame) {
  RawMethodKey key{FrameType::untagPointer(frame.method), FrameType::rawTag(frame.bci, frame.method)};
  auto cached = _raw_method_cache.find(key);
  if (cached != _raw_method_cache.end()) {
    Counters::increment(RAW_FRAME_RESOLVE_CACHE_HITS);
    if (cached->second == nullptr) {
      return unknownMethod();
    }
    return cached->second;
  }

  ResolvedMethod resolved;
  if (!JVMSupport::resolve(frame.method, frame.bci, resolved)) {
    _raw_method_cache.emplace(key, nullptr);
    return unknownMethod();
  }
  // Refilled even if the row was filled in an earlier chunk: that only proves
  // the frame's (Method*, tag) named this method then, while resolve() just
  // checked it again. The fill reads only `resolved`, never VM metadata, so
  // unlike fillMethod() it needs no landing pad.
  MethodInfo *mi = &(*_method_map)[MethodMap::makeRawKey(key.method, key.tag)];
  fillJavaMethodInfo(mi, resolved);
  if (mi->_key == 0) {
    mi->_key = _method_map->allocId();  // see fillMethod() on why not size()+1
  }
  mi->_mark = true;
  _raw_method_cache.emplace(key, mi);
  return mi;
}

MethodInfo *Lookup::fillMethod(ASGCT_CallFrame &frame, jmethodID method_id,
                               jint bci, ProfiledThread* const prof_thread) {

  assert(prof_thread != nullptr);
  assert(method_id != nullptr && "Already filtered by caller");
  // Reinstates the thread's previous landing pad on every exit from this
  // frame. Leaving ours installed past the end of this frame would leave
  // checkFault() jumping into a dead stack frame.
  JmpCtxScope jmp_scope(prof_thread);
  ResolveMethodState state;

  sigjmp_buf crash_protection_ctx;
  // The savemask is CRASH_PROTECTION_SAVEMASK; restore() below reapplies the mask
  // on macOS (see guards.h).
  if (sigsetjmp(crash_protection_ctx, ::CRASH_PROTECTION_SAVEMASK) != 0) {
    // checkFault() absorbed a fault raised somewhere in fillMethod() and
    // jumped back here, bypassing the SIGNAL_HANDLER_GUARD() destructor in
    // segvHandler()/busHandler(); compensate for it, then restore() the landing
    // pad and mask before touching anything else.
    SIGNAL_HANDLER_UNWIND_AFTER_LONGJMP();
    jmp_scope.restore();
    Counters::increment(METHOD_RESOLVE_FAULT_RECOVERED);
    // state.release() may fault. Unfortunately, it faults outside of profiler
    // code where checkFault() can not absorb.
    state.release();
    // A member, already filled above -- no map lookup, no allocation, and no
    // reliance on a local surviving siglongjmp (the value of a non-volatile
    // local assigned after sigsetjmp() is indeterminate here).
    return &_unknown_method;
  }
  jmp_scope.install(&crash_protection_ctx);


  // Inject fault to test siglongjmp protection. Sits inside the window
  // resolveMethod() arms around this function, which is the point: this is
  // never compiled into a production build (it needs -PenableFaultInjection).
  INJECT_CRASH_LIKELY();

  // BCI_VTABLE_RECEIVER: method holds a VMSymbol* (see vmEntry.h). Resolve
  // to a class_id via the per-dump cache once, then key MethodMap by the
  // resolved class_id so two distinct Symbol addresses for the same class
  // name (class unload + reload within a chunk) collapse to one MethodInfo
  // row.
  u32 vtable_class_id = 0;
  bool vtable_hidden = false;
  VTableReceiverEntry entry{0, false, false, BCI_VTABLE_RECEIVER, BCI_VTABLE_RECEIVER};
  if (isVTableReceiverBci(bci)) {
    entry = resolveVTableReceiverCached((void *)method_id, bci);
    vtable_class_id = entry.class_id;
    // Tri-state: the authoritative verdicts come from the capture; the
    // unknown state falls back to the name heuristic on the stored class
    // name, the same verdict isClassHidden() would give that class entry --
    // unless an authoritative verdict already superseded it for this Symbol
    // earlier in the dump, in which case that verdict stands.
    vtable_hidden = bci != BCI_VTABLE_RECEIVER
        ? bci == BCI_VTABLE_RECEIVER_HIDDEN
        : (entry.verdict != BCI_VTABLE_RECEIVER
               ? entry.verdict == BCI_VTABLE_RECEIVER_HIDDEN
               : entry.hidden);
  }

  MethodInfo *mi = &(*_method_map)[methodKey(frame, method_id, bci, vtable_class_id, vtable_hidden)];

  if (!mi->_mark) {
    bool first_time = mi->_key == 0;
    bool filled = true;
    mi->_unloaded = false;
    mi->_hidden = false;
    if (bci == BCI_ERROR) {
      fillNativeMethodInfo(mi, (const char *)method_id, nullptr, state);
    } else if (bci == BCI_NATIVE_FRAME) {
      const char *name = (const char *)method_id;
      fillNativeMethodInfo(mi, name,
                           Profiler::instance()->getLibraryName(name), state);
    } else if (bci == BCI_NATIVE_FRAME_REMOTE) {
      // Unpack remote symbolication data using utility struct
      // Layout: pc_offset (44 bits) | mark (3 bits) | lib_index (15 bits)
      unsigned long packed_remote_frame = frame.packed_remote_frame;
      uintptr_t pc_offset = Profiler::RemoteFramePacker::unpackPcOffset(packed_remote_frame);
      [[maybe_unused]] char mark = Profiler::RemoteFramePacker::unpackMark(packed_remote_frame);
      uint32_t lib_index = Profiler::RemoteFramePacker::unpackLibIndex(packed_remote_frame);

      TEST_LOG("Unpacking remote frame: packed=0x%zx, pc_offset=0x%lx, mark=%d, lib_index=%u",
               packed_remote_frame, pc_offset, (int)mark, lib_index);

      // Lookup library by index to get build_id
      // Note: This is called during JFR serialization with lockAll() held (see Profiler::dump),
      // so the library array is stable - no concurrent dlopen_hook calls can modify it.
      CodeCache* lib = Libraries::instance()->getLibraryByIndex(lib_index);
      if (lib != nullptr && lib->hasBuildId() && Profiler::instance()->isRemoteSymbolication()) {
        TEST_LOG("Found library: %s, build_id=%s", lib->name(), lib->buildId());
        // Remote symbolication: defer to backend
        RemoteFrameInfo rfi(lib->buildId(), pc_offset, lib_index);
        fillRemoteFrameInfo(mi, &rfi);
      } else if (lib != nullptr) {
        // Locally unsymbolized: render as [libname+0xoffset]
        char name_buf[256];
        const char* s = lib->name();
        const char* basename = strrchr(s, '/');
        if (basename) basename++; else basename = s;
        snprintf(name_buf, sizeof(name_buf), "[%s+0x%" PRIxPTR "]", basename, pc_offset);
        fillNativeMethodInfo(mi, name_buf, nullptr, state);
      } else {
        TEST_LOG("WARNING: Library lookup failed for index %u", lib_index);
        fillNativeMethodInfo(mi, "unknown_library", nullptr, state);
      }
    } else if (isVTableReceiverBci(bci)) {
      // HotSpot walkers store a raw VMSymbol* in method_id for this frame.
      // resolveVTableReceiverCached supplies the class id or the unresolved
      // fallback and counts VTABLE_RECEIVER_RESOLVE_FAILED on resolution failure.
      mi->_class = vtable_class_id;
      mi->_name = _symbols.lookup("<vtable_receiver>");
      mi->_sig = _symbols.lookupSignature("()V");
      mi->_type = FRAME_NATIVE;
      mi->_is_entry = false;
      mi->_hidden = vtable_hidden;
    } else {
      filled = fillJavaMethodInfo(mi, method_id, first_time, state);
    }
    // Mark last, never before the fill above, and only when the fill actually
    // ran to completion. Two distinct ways the fill can not reach here:
    //   1. It can siglongjmp straight out of this whole function (fillMethod)
    //      on stale VM metadata -- ordering alone handles that, since the
    //      unwind skips this statement (and everything below it) entirely.
    //   2. fillJavaMethodInfo() can return normally without touching mi at
    //      all (PushLocalFrame failed, or the JVM isn't in JVMTI_PHASE_START/
    //      JVMTI_PHASE_LIVE) -- control returns here just like the success
    //      case, so ordering alone does NOT catch this one; its `filled`
    //      return value does.
    // Marking (or allocating a key for) an unfilled row would leave it
    // permanently stuck as an empty class/name/sig typed FRAME_INTERPRETED:
    // writeMethods() serializes any marked row, and every later frame with
    // this key would reuse it via the _mark fast path in resolveMethod(),
    // rather than retrying the fill. Left unmarked, the row is retried by the
    // next frame that needs it, and eventually aged out by
    // cleanupUnreferencedMethods() if nothing ever fills it.
    if (filled) {
      if (first_time) {
        // Allocate a method-pool id that is unique among live methods. Must not
        // be derived from the map size: cleanupUnreferencedMethods() erases
        // entries, so size()+1 would reissue an id still owned by a surviving
        // method, producing duplicate ids in the chunk's method constant pool
        // (PROF-15130). The allocator recycles ids freed on erase instead.
        mi->_key = _method_map->allocId();
      }
      mi->_mark = true;
    } else {
      // Unfilled: mi stays unmarked (see above) for a future frame to retry,
      // but *this* frame still needs a valid, already-marked row to reference
      // right now -- the shared unknown-method row, same as every other
      // resolution-failed path in this function (nullptr method_id above,
      // raw-pointer resolve failure, the siglongjmp recovery branch).
      // Returning mi itself here would hand the caller a key of 0 (never
      // allocated) for a row writeMethods() will never emit, a dangling
      // method-pool reference in the chunk.
      return unknownMethod();
    }
  }

  return mi;
}

u32 Lookup::getPackage(const char *class_name) {
  const char *package = strrchr(class_name, '/');
  if (package == NULL) {
    return 0;
  }
  if (package[1] >= '0' && package[1] <= '9') {
    // Seems like a hidden or anonymous class, e.g. com/example/Foo/0x012345
    do {
      if (package == class_name)
        return 0;
    } while (*--package != '/');
  }
  if (class_name[0] == '[') {
    class_name = strchr(class_name, 'L') + 1;
  }
  // A failed insert also yields 0, which means "no package".
  return _packages.lookup(class_name, package - class_name);
}

u32 Lookup::getSymbol(const char *name) { return _symbols.lookup(name); }

char *Recording::_agent_properties = NULL;
char *Recording::_jvm_args = NULL;
char *Recording::_jvm_flags = NULL;
char *Recording::_java_command = NULL;

Recording::Recording(int fd, Arguments &args)
    : _fd(fd), _output(fd), _method_map(), _arena_inputs(), _arena_reemit(false),
      _has_malloc_free_held(false), _malloc_free_held(0),
      _has_post_flush(false) {

  // A failed constructor owns no descriptor: newRecording() closes fd itself.
  if (!_output.good()) {
    _fd = -1;
    return;
  }

  memset(_post_flush_live, 0, sizeof(_post_flush_live));
  memset(_post_flush_max, 0, sizeof(_post_flush_max));

  args.save(_args);
  _chunk_start = static_cast<off_t>(_output.size());
  _start_time = OS::micros();
  _start_ticks = TSC::ticks();
  _recording_start_time = _start_time;
  _recording_start_ticks = _start_ticks;
  _bytes_written = 0;

#if defined(__linux__) && defined(__GLIBC__)
  _arena_inputs = MallocArenaInputs::capture();
#endif

  _tid = OS::threadId();
  _active_index.store(0, std::memory_order_relaxed);

  VM::jvmti()->GetAvailableProcessors(&_available_processors);

  writeHeader(_buf);
  writeMetadata(_buf);
  writeSettings(_buf, args);
  if (!args.hasOption(NO_SYSTEM_INFO)) {
    writeOsCpuInfo(_buf);
    writeJvmInfo(_buf);
  }
  if (!args.hasOption(NO_SYSTEM_PROPS)) {
    writeSystemProperties(_buf);
  }
  if (!args.hasOption(NO_NATIVE_LIBS)) {
    _recorded_lib_count = 0;
    writeNativeLibraries(_buf);
  } else {
    _recorded_lib_count = -1;
  }
  if (!flush(_buf)) {
    _fd = -1;
    return;
  }

  _cold_io = false;
  _cpu_monitor_enabled = !args.hasOption(NO_CPU_LOAD);
  if (_cpu_monitor_enabled) {
    _last_times.proc.real =
        OS::getProcessCpuTime(&_last_times.proc.user, &_last_times.proc.system);
    _last_times.total.real =
        OS::getTotalCpuTime(&_last_times.total.user, &_last_times.total.system);
  }
}

Recording::~Recording() {
  if (_fd >= 0) {
    finishChunk(true);
    _output.closeTarget(_fd);
  }
}

RecordingOutput::Delivery Recording::closeOutput() {
  RecordingOutput::Delivery delivery = _output.sealAndClose(_first_retained_chunk, _chunk_sequence);
  if (delivery) _fd = -1;
  return delivery;
}

bool Recording::copyTo(int target_fd) {
  off_t end = finishChunk(true);
  return end >= 0 && OS::copyFile(_fd, target_fd, 0, end);
}

off_t Recording::finishChunk() { return finishChunk(false); }

off_t Recording::finishChunk(bool end_recording, bool do_cleanup) {
  if (!_output.good()) return -1;
  if (!_chunk_open) return static_cast<off_t>(_output.size());
  ColdIoScope cold(*this);
  off_t end = finishChunkContents(end_recording, do_cleanup);
  if (end >= 0) _chunk_open = false;
  return end;
}

off_t Recording::finishChunkContents(bool end_recording, bool do_cleanup) {
  jvmtiEnv *jvmti = VM::jvmti();
  JNIEnv *env = VM::jni();

  jclass *classes = nullptr;
  jint count = 0;
  // Pin all currently-loaded classes for the duration of finishChunk().
  // resolveMethod() calls GetLineNumberTable/GetClassSignature/GetMethodName on
  // jmethodIDs of classes that were loaded when the sample was taken but could
  // be unloaded concurrently by the GC before we flush.  Holding a local JNI
  // reference to each class makes it a GC root, closing that race window.
  // Note: this only guards against concurrent unloading that starts AFTER this
  // call.  Classes already unloaded before finishChunk() was entered are not
  // present in the list and receive no protection here.
  jvmtiError err = jvmti->GetLoadedClasses(&count, &classes);
  auto unpin = [env, jvmti, count](jclass* pinned) {
    for (int i = 0; i < count; ++i) env->DeleteLocalRef(pinned[i]);
    jvmti->Deallocate(reinterpret_cast<unsigned char*>(pinned));
  };
  std::unique_ptr<jclass, decltype(unpin)> pins(err == JVMTI_ERROR_NONE ? classes : nullptr, unpin);
  // fjmethodid=lazy resolves raw frames only of these classes: they stay
  // pinned until the local references are deleted below. Always called, so a
  // failed GetLoadedClasses() leaves no list at all rather than a stale one,
  // and ended on every exit from this function.
  JVMSupport::beginDump(env, err ? nullptr : classes, err ? 0 : count);
  struct DumpScope {
    ~DumpScope() { JVMSupport::endDump(); }
  } dump_scope;

  flush(&_cpu_monitor_buf);

  writeNativeLibraries(_buf);

  const ObjectSampler *oSampler = ObjectSampler::instance();
  // write the engine dependent setting
  if (oSampler->_record_allocations) {
    writeIntSetting(_buf, T_ALLOC, "interval", oSampler->_interval);
  }
  if (oSampler->_record_liveness) {
    writeIntSetting(_buf, T_HEAP_LIVE_OBJECT, "interval", oSampler->_interval);
    writeIntSetting(_buf, T_HEAP_LIVE_OBJECT, "capacity",
                    LivenessTracker::instance()->_table_cap);
    writeIntSetting(_buf, T_HEAP_LIVE_OBJECT, "maximum capacity",
                    LivenessTracker::instance()->_table_max_cap);
  }
  writeDatadogProfilerConfig(
      _buf, Profiler::instance()->cpuEngine()->interval() / 1000000,
      Profiler::instance()->wallEngine()->interval() / 1000000,
      oSampler->_record_allocations ? oSampler->_interval : 0L,
      oSampler->_record_liveness ? oSampler->_interval : 0L,
      oSampler->_record_liveness ? LivenessTracker::instance()->_table_cap : 0L,
      oSampler->_record_liveness ? LivenessTracker::instance()->subsampleRatio()
                                 : 0.0,
      oSampler->_gc_generations, Profiler::instance()->eventMask(),
      Profiler::instance()->cpuEngine()->name());

  _stop_time = OS::micros();
  _stop_ticks = TSC::ticks();

  if (end_recording) {
    writeRecordingInfo(_buf);
  }

  // this will not report correct counts for any counters updated during writing
  // the constant pool because it just isn't worth the complexity and cost of
  // being able to account for the resources used in serialization during
  // serialization. Some counters we verify to balance (e.g. the anonymous
  // dictionaries) will be reported as positive, others (e.g. the classes
  // dictionary) will reflect the previous serialization. That is, some level of
  // familiarity with the code base will be required to use this diagnostic
  // information for now.
  if (!_output.good()) return -1;
  updateNativeMemStats();
  writeCounters(_buf);
  writeNativeMem(_buf);
  writeMallocArenaEvents(_buf);

  // Keep a simple stats for where we failed to unwind
  // For the sakes of simplicity we are not keeping the count of failed unwinds which would also be
  // just 'eventually consistent' because we do not want to block the unwinding while writing out the stats.
  if (!_output.good()) return -1;
  writeUnwindFailures(_buf);

  for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
    flush(&_buf[i]);
  }
  if (!_output.good()) return -1;

  off_t cpool_offset = static_cast<off_t>(_output.size());
  int count_offset_in_cpool = 0;
  int pool_count = writeCpool(_buf, &count_offset_in_cpool);
  if (!flush(_buf)) return -1;

  off_t cpool_end = static_cast<off_t>(_output.size());

  // Patch cpool size field
  _buf->putVar32(0, cpool_end - cpool_offset);
  if (!patch(_buf, 5, cpool_offset)) return -1;

  // Patch the constant pool count placeholder (written as a 1-byte put8 in
  // writeCpool). Done flush-safe via pwrite to the FILE offset, mirroring the
  // size patch above: _buf has been flushed/reset, so _buf->data() is scratch.
  _buf->put8(0, (char)pool_count);
  if (!patch(_buf, 1, cpool_offset + count_offset_in_cpool)) return -1;

  off_t chunk_end = static_cast<off_t>(_output.size());

  // // Workaround for JDK-8191415: compute actual TSC frequency, in case JFR is
  // wrong
  u64 tsc_frequency = TSC::frequency();
  // if (tsc_frequency > 1000000000) {
  //     tsc_frequency = (u64)(double(_stop_ticks - _start_ticks) /
  //     double(_stop_time - _start_time) * 1000000);
  // }

  // Patch chunk header
  _buf->put64(chunk_end - _chunk_start);
  _buf->put64(cpool_offset - _chunk_start);
  _buf->put64(68);
  _buf->put64(_start_time * 1000);
  _buf->put64((_stop_time - _start_time) * 1000);
  _buf->put64(_start_ticks);
  _buf->put64(tsc_frequency);
  if (!patch(_buf, 56, _chunk_start + 8)) return -1;

  OS::freePageCache(_fd, _chunk_start);

  _buf->reset();

  // Run method_map cleanup while the class pins from GetLoadedClasses are still
  // held.  Line number tables are now malloc'd copies (fillJavaMethodInfo copies
  // the JVMTI buffer and calls Deallocate() immediately), so ~SharedLineNumberTable()
  // calls free() — safe regardless of class-unload state.  Cleanup runs before
  // DeleteLocalRef to ensure erased jmethodID keys have not yet been recycled by
  // a newly-loaded class.
  if (do_cleanup) {
    cleanupUnreferencedMethods();
  }

  // Serialization (and, on this path, method-map cleanup) is complete: the
  // dictionary has grown and any memory cleanupUnreferencedMethods() just
  // freed is already reflected in NativeMem. Capture that state now for the
  // next chunk to emit, and refresh the JNI-visible counter mirrors so a live
  // process reading getDebugCounters0() after a dump() sees post-serialization
  // values rather than pre-.
  capturePostFlushNativeMem();

  JVMSupport::endDump();

  return chunk_end;
}

#ifdef UNIT_TEST
void (*Recording::continuationHookForTest)(Recording::ContinuationStage) = nullptr;
#define runContinuationHookForTest(stage) \
  do { if (continuationHookForTest != nullptr) continuationHookForTest(stage); } while (0)
#else
#define runContinuationHookForTest(stage) do {} while (0)
#endif

// Finish the current chunk and consume the qualified destination descriptor.
// Failed delivery retains every sealed chunk in the source; new observations
// begin a new chunk after that retained prefix, not inside its patched header.
RecordingOutput::Delivery Recording::switchChunk(int fd) {
  if (_chunk_sequence == std::numeric_limits<u64>::max()) {
    _output.invalidate(EOVERFLOW);
    _output.closeTarget(fd);
    return {};
  }
  off_t end = finishChunk(/*end_recording=*/true, /*do_cleanup=*/true);
  if (end < 0) {
    _output.closeTarget(fd);
    return {};
  }
  RecordingOutput::Delivery delivery = _output.deliverAndClose(fd, _first_retained_chunk, _chunk_sequence);
  if (!_output.good()) return {};
  if (delivery) {
    // Delivered chunks leave this recording's custody even if the source cannot restart.
    _first_retained_chunk = _chunk_sequence + 1;
    runContinuationHookForTest(ContinuationStage::BEFORE_RESTART);
    if (!_output.restart()) {
      delivery.continuation_failed = true;
      return delivery;
    }
    runContinuationHookForTest(ContinuationStage::AFTER_RESTART);
    _chunk_start = 0;
    _bytes_written = 0;
  } else {
    _chunk_start = end;
  }
  _start_time = _stop_time;
  _start_ticks = _stop_ticks;
  ++_chunk_sequence;
  _chunk_open = true;
  // Every new chunk re-emits the arena state, whether or not the dump delivered.
  _arena_reemit = true;

  {
    // Dump holds every stripe, so no deferral can add a segment meanwhile.
    WallClockBlockTracker::EpochStarts pending;
    Profiler::instance()->blockTracker()->collectUnownedEpochStarts(pending);
    pruneWallEpochs(pending);
  }

  {
    // Past a failure these writers touch only this dead recording and lazy caches.
    ColdIoScope cold(*this);
    writeHeader(_buf);
    writeMetadata(_buf);
    writeSettings(_buf, _args);
    if (!_args.hasOption(NO_SYSTEM_INFO)) {
      writeOsCpuInfo(_buf);
      writeJvmInfo(_buf);
    }
    if (!_args.hasOption(NO_SYSTEM_PROPS)) writeSystemProperties(_buf);
    if (!_args.hasOption(NO_NATIVE_LIBS)) {
      _recorded_lib_count = 0;
      writeNativeLibraries(_buf);
    } else {
      _recorded_lib_count = -1;
    }
    for (auto& entry : _wall_epochs) {
      recordWallClockEpoch(_buf, &entry.second);
    }
    flush(_buf);
  }
  // The output was good on entry, so a bad output means this block failed.
  if (!_output.good()) delivery.continuation_failed = static_cast<bool>(delivery);
  return delivery;
}

void Recording::pruneWallEpochs(const WallClockBlockTracker::EpochStarts& pending) {
  for (auto it = _wall_epochs.begin(); it != _wall_epochs.end();) {
    if (!std::binary_search(pending.begin(), pending.end(), it->first)) {
      it = _wall_epochs.erase(it);
    } else {
      ++it;
    }
  }
  _wall_epoch_prune_threshold = std::max(kMinWallEpochPruneThreshold, 2 * _wall_epochs.size());
}

void Recording::cpuMonitorCycle() {
  if (!_cpu_monitor_enabled)
    return;

  CpuTimes times;
  times.proc.real = OS::getProcessCpuTime(&times.proc.user, &times.proc.system);
  times.total.real =
      OS::getTotalCpuTime(&times.total.user, &times.total.system);

  float proc_user = 0, proc_system = 0, machine_total = 0;

  if (times.proc.real != (u64)-1 && times.proc.real > _last_times.proc.real) {
    float delta =
        (times.proc.real - _last_times.proc.real) * _available_processors;
    proc_user = ratio((times.proc.user - _last_times.proc.user) / delta);
    proc_system = ratio((times.proc.system - _last_times.proc.system) / delta);
  }

  if (times.total.real != (u64)-1 &&
      times.total.real > _last_times.total.real) {
    float delta = times.total.real - _last_times.total.real;
    machine_total =
        ratio(((times.total.user + times.total.system) -
               (_last_times.total.user + _last_times.total.system)) /
              delta);
    if (machine_total < proc_user + proc_system) {
      machine_total = ratio(proc_user + proc_system);
    }
  }

  recordCpuLoad(&_cpu_monitor_buf, proc_user, proc_system, machine_total);
  flushIfNeeded(&_cpu_monitor_buf, BUFFER_LIMIT);

  _last_times = times;
}

void Recording::cleanupUnreferencedMethods() {
  if (!_args._enable_method_cleanup) {
    return;  // Feature disabled
  }

  const int AGE_THRESHOLD = 3;  // Remove after 3 consecutive chunks without reference
  size_t removed_count = 0;
  size_t removed_with_line_tables = 0;
  [[maybe_unused]] size_t total_before = _method_map.size();

  for (MethodMap::iterator it = _method_map.begin(); it != _method_map.end(); ) {
    MethodInfo& mi = it->second;

    if (!mi._referenced) {
      // Method not referenced in this chunk
      mi._age++;

      if (mi._age >= AGE_THRESHOLD) {
        // Method hasn't been used for N chunks, safe to remove
        // SharedLineNumberTable will be automatically deallocated via shared_ptr destructor
        bool has_line_table = (mi._line_number_table != nullptr && mi._line_number_table->_table != nullptr);
        if (has_line_table) {
          removed_with_line_tables++;
        }
        // Recycle the erased method's pool id so a later method can reuse it
        // without colliding with any still-live method (PROF-15130).
        _method_map.freeId(mi._key);
        it = _method_map.erase(it);
        removed_count++;
        continue;
      }
    } else {
      // Method was referenced, reset age
      mi._age = 0;
    }

    ++it;
  }

  if (removed_count > 0) {
    TEST_LOG("Cleaned up %zu unreferenced methods (age >= %d chunks, %zu with line tables, total: %zu -> %zu)",
            removed_count, AGE_THRESHOLD, removed_with_line_tables, total_before, _method_map.size());

    // Log current count of live line number tables
    [[maybe_unused]] long long live_tables = Counters::getCounter(LINE_NUMBER_TABLES);
    TEST_LOG("Live line number tables after cleanup: %lld", live_tables);
  }
}

void Recording::appendRecording(const char *target_file, size_t size) {
  int append_fd = open(target_file, O_WRONLY);
  if (append_fd >= 0) {
    lseek(append_fd, 0, SEEK_END);
    if (!OS::copyFile(_fd, append_fd, 0, size)) {
      Log::warn("Failed to append complete JFR recording to %s", target_file);
    }
    close(append_fd);
  } else {
    Log::warn("Failed to open JFR recording at %s: %s", target_file,
              strerror(errno));
  }
}

RecordingBuffer *Recording::buffer(int lock_index) { return &_buf[lock_index]; }

bool Recording::parseAgentProperties() {
  JNIEnv *env = VM::jni();
  jclass vm_support = env->FindClass("jdk/internal/vm/VMSupport");
  if (vm_support == NULL) {
    env->ExceptionClear();
    vm_support = env->FindClass("sun/misc/VMSupport");
  }
  if (vm_support != NULL) {
    jmethodID get_agent_props = env->GetStaticMethodID(
        vm_support, "getAgentProperties", "()Ljava/util/Properties;");
    jmethodID to_string = env->GetMethodID(env->FindClass("java/lang/Object"),
                                           "toString", "()Ljava/lang/String;");
    if (get_agent_props != NULL && to_string != NULL) {
      jobject props = env->CallStaticObjectMethod(vm_support, get_agent_props);
      jniExceptionCheck(env);
      if (props != NULL && !env->ExceptionCheck()) {
        jstring str = (jstring)env->CallObjectMethod(props, to_string);
        jniExceptionCheck(env);
        if (str != NULL && !env->ExceptionCheck()) {
          _agent_properties = (char *)env->GetStringUTFChars(str, NULL);
        }
      }
    }
  }
  env->ExceptionClear();

  if (_agent_properties == NULL) {
    return false;
  }

  char *p = _agent_properties + 1;
  p[strlen(p) - 1] = 0;

  while (*p) {
    if (strncmp(p, "sun.jvm.args=", 13) == 0) {
      _jvm_args = p + 13;
    } else if (strncmp(p, "sun.jvm.flags=", 14) == 0) {
      _jvm_flags = p + 14;
    } else if (strncmp(p, "sun.java.command=", 17) == 0) {
      _java_command = p + 17;
    }

    if ((p = strstr(p, ", ")) == NULL) {
      break;
    }

    *p = 0;
    p += 2;
  }

  return true;
}

bool Recording::flush(Buffer *buf) {
  size_t bytes = buf->offset();
  if (!_output.append(buf->data(), bytes)) {
    // Hot-path bytes stay owned with every dictionary they reference; a cold
    // sequence discards _buf[0]'s bytes so it can keep writing.
    if (_cold_io) holdColdFailure();
    return false;
  }
  atomicInc(_bytes_written, bytes);
  buf->reset();
  return true;
}

// Cold writers keep appending to _buf[0] until their sequence checks the
// output, so every failed cold flush empties it. Its bytes are not kept: the
// output stays failed and no later step reads them.
void Recording::holdColdFailure() {
  _cold_failed = true;
  _buf->reset();
}

void Recording::endColdIo() {
  _cold_io = false;
  if (!_cold_failed) return;
  _cold_failed = false;
  _buf->reset();
}

bool Recording::patch(Buffer* buf, size_t size, off_t offset) {
  return _output.patch(buf->data(), size, offset);
}

// False when a needed flush failed. Hot callers then still hold the bytes and
// pre-reservation callers must abort their serializer, not append past them.
bool Recording::flushIfNeeded(Buffer *buf, int limit) {
  return buf->offset() < limit || flush(buf);
}

void Recording::writeMetadata(Buffer *buf) {
  int metadata_start = buf->skip(5); // size will be patched later
  buf->putVar64(T_METADATA);
  buf->putVar64(_start_ticks);
  buf->put8(0);
  buf->put8(1);

  std::vector<std::string> &strings = JfrMetadata::strings();
  buf->putVar64(strings.size());
  for (size_t i = 0; i < strings.size(); i++) {
    const char *string = strings[i].c_str();
    int length = strlen(string);
    if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - length)) return;
    buf->putUtf8(string, length);
  }

  writeElement(buf, JfrMetadata::root());

  buf->putVar32(metadata_start, buf->offset() - metadata_start);
  flushIfNeeded(buf);
}

void Recording::writeHeader(Buffer *buf) {
  buf->put("FLR\0", 4); // magic
  buf->put16(2);        // major
  buf->put16(0);        // minor
  buf->put64(
      1024 * 1024 *
      1024); // chunk size (initially large, for JMC to skip incomplete chunk)
  buf->put64(0);                  // cpool offset
  buf->put64(0);                  // meta offset
  buf->put64(_start_time * 1000); // start time, ns
  buf->put64(0);                  // duration, ns
  buf->put64(_start_ticks);       // start ticks
  buf->put64(TSC::frequency());   // ticks per sec
  buf->put32(1);                  // features
  flushIfNeeded(buf);
}

size_t Recording::countSerializableChildren(
    const std::vector<const Element *> &children, int depth) {
  // Children one level deeper than `depth` are what writeElement() would
  // truncate on its own depth check, so exclude them here too, before being
  // counted, so child_count always matches the number of children actually
  // serialized below (an inflated count would make the metadata stream
  // itself malformed).
  bool truncate_children = depth + 1 > 10;

  size_t child_count = 0;
  for (size_t i = 0; i < children.size(); i++) {
    if (children[i] == nullptr) {
      Counters::increment(METADATA_TREE_NULL_CHILD);
      fprintf(stderr, "[ddprof] [WARN] writeElement skipping null child at index %zu\n", i);
    } else if (truncate_children) {
      Counters::increment(METADATA_TREE_DEPTH_EXCEEDED);
      fprintf(stderr, "[ddprof] [WARN] writeElement truncating child at index %zu, depth limit exceeded\n", i);
    } else {
      child_count++;
    }
  }
  return child_count;
}

void Recording::writeElement(Buffer *buf, const Element *e, int depth) {
  if (e == nullptr) {
    return;
  }

  buf->putVar64(e->_name);

  buf->putVar64(e->_attributes.size());
  for (size_t i = 0; i < e->_attributes.size(); i++) {
    flushIfNeeded(buf);
    buf->putVar64(e->_attributes[i]._key);
    buf->putVar64(e->_attributes[i]._value);
  }

  bool truncate_children = depth + 1 > 10;
  size_t child_count = countSerializableChildren(e->_children, depth);

  buf->putVar64(child_count);
  if (!truncate_children) {
    for (size_t i = 0; i < e->_children.size(); i++) {
      if (e->_children[i] == nullptr) {
        continue;
      }
      flushIfNeeded(buf);
      writeElement(buf, e->_children[i], depth + 1);
    }
  }
  flushIfNeeded(buf);
}

void Recording::writeRecordingInfo(Buffer *buf) {
  int start = buf->skip(5);
  buf->putVar64(T_ACTIVE_RECORDING);
  buf->putVar64(_recording_start_ticks);
  buf->putVar64(_stop_ticks - _recording_start_ticks);
  buf->putVar64(_tid);
  buf->put8(0);
  buf->put8(1);
  buf->putUtf8("java-profiler " PROFILER_VERSION);
  buf->putUtf8("java-profiler.jfr");
  buf->putVar64(MAX_JLONG);
  if (VM::hotspot_version() >= 14) {
    buf->put8(0);
  }
  buf->put8(0);
  buf->putVar64(_recording_start_time / 1000);
  buf->putVar64((_stop_time - _recording_start_time) / 1000);
  buf->putVar32(start, buf->offset() - start);
  flushIfNeeded(buf);
}

void Recording::writeSettings(Buffer *buf, Arguments &args) {
  writeBoolSetting(buf, T_ACTIVE_RECORDING, "asyncprofiler", true);
  writeStringSetting(buf, T_ACTIVE_RECORDING, "version", PROFILER_VERSION);
  writeIntSetting(buf, T_ACTIVE_RECORDING, "tscfrequency", TSC::frequency());
  writeStringSetting(buf, T_ACTIVE_RECORDING, "loglevel",
                     Log::LEVEL_NAME[Log::level()]);
  writeBoolSetting(buf, T_ACTIVE_RECORDING, "hotspot", VM::isHotspot());
  writeBoolSetting(buf, T_ACTIVE_RECORDING, "openj9", VM::isOpenJ9());
  writeBoolSetting(buf, T_ACTIVE_RECORDING, "j9AsgctDeadlockRisk",
                   Profiler::instance()->j9AsgctDeadlockRisk());
  writeBoolSetting(buf, T_ACTIVE_RECORDING, "sanityCheckFailed",
                   Profiler::instance()->sanityCheckFailed());
  if (Profiler::instance()->sanityCheckFailed()) {
    writeStringSetting(buf, T_ACTIVE_RECORDING, "sanityCheckDetail",
                       Profiler::instance()->sanityCheckMessage());
  }
  for (auto attribute : args._context_attributes) {
    writeStringSetting(buf, T_ACTIVE_RECORDING, "contextattribute",
                       attribute.c_str());
  }

  if (!((args._event != NULL && strcmp(args._event, EVENT_NOOP) != 0) ||
        args._cpu >= 0)) {
    writeBoolSetting(buf, T_EXECUTION_SAMPLE, "enabled", false);
  } else {
    writeBoolSetting(buf, T_EXECUTION_SAMPLE, "enabled", true);
    writeIntSetting(buf, T_EXECUTION_SAMPLE, "interval",
                    args.cpuSamplerInterval());
  }
  writeBoolSetting(buf, T_METHOD_SAMPLE, "enabled", args._wall >= 0);
  if (args._wall >= 0) {
    writeIntSetting(buf, T_METHOD_SAMPLE, "interval",
                    args._wall ? args._wall : DEFAULT_WALL_INTERVAL);
  }

  writeBoolSetting(buf, T_ALLOC, "enabled", args._record_allocations);
  writeBoolSetting(buf, T_HEAP_LIVE_OBJECT, "enabled", args._record_liveness);
  writeBoolSetting(buf, T_REFERENCE_CHAIN, "enabled", args._reference_chains);
  writeBoolSetting(buf, T_MALLOC, "enabled", args._nativemem >= 0);
  if (args._nativemem >= 0) {
    writeIntSetting(buf, T_MALLOC, "nativemem", args._nativemem);
    // samplingInterval=-1 signals "record every allocation"; mirrors shouldSample's interval<=1 threshold.
    writeIntSetting(buf, T_MALLOC, "samplingInterval", args._nativemem <= 1 ? -1 : args._nativemem);
  }

  writeBoolSetting(buf, T_ACTIVE_RECORDING, "debugSymbols",
                   VM::libjvm()->hasDebugSymbols());
  writeBoolSetting(buf, T_ACTIVE_RECORDING, "kernelSymbols",
                   Symbols::haveKernelSymbols());
  writeStringSetting(buf, T_ACTIVE_RECORDING, "cpuEngine",
                     Profiler::instance()->cpuEngine()->name());
  writeStringSetting(buf, T_ACTIVE_RECORDING, "wallEngine",
                     Profiler::instance()->wallEngine()->name());
  writeStringSetting(buf, T_ACTIVE_RECORDING, "cstack",
                     Profiler::instance()->cstack());
  flushIfNeeded(buf);
}

void Recording::writeStringSetting(Buffer *buf, int category, const char *key,
                                   const char *value) {
  if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT -
                         (2 * MAX_STRING_LENGTH + MAX_JFR_EVENT_SIZE))) {
    return;
  }
  int start = buf->skip(5);
  buf->putVar64(T_ACTIVE_SETTING);
  buf->putVar64(_start_ticks);
  buf->put8(0);
  buf->putVar64(_tid);
  buf->put8(0);
  buf->putVar64(category);
  buf->putUtf8(key);
  buf->putUtf8(value);
  buf->putVar32(start, buf->offset() - start);
  flushIfNeeded(buf);
}

void Recording::writeBoolSetting(Buffer *buf, int category, const char *key,
                                 bool value) {
  writeStringSetting(buf, category, key, value ? "true" : "false");
}

void Recording::writeIntSetting(Buffer *buf, int category, const char *key,
                                long long value) {
  char str[32];
  snprintf(str, sizeof(str), "%lld", value);
  writeStringSetting(buf, category, key, str);
}

void Recording::writeListSetting(Buffer *buf, int category, const char *key,
                                 const char *base, int offset) {
  while (offset != 0) {
    writeStringSetting(buf, category, key, base + offset);
    offset = ((int *)(base + offset))[-1];
  }
  flushIfNeeded(buf);
}

void Recording::writeDatadogSetting(Buffer *buf, int length, const char *name,
                                    const char *value, const char *unit) {
  if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - length)) return;
  int start = buf->skip(MAX_VAR32_LENGTH);
  buf->putVar64(T_DATADOG_SETTING);
  buf->putVar64(_start_ticks);
  buf->put8(0); // no duration, but required for compatibility with equivalent
                // Java event
  buf->putVar32(_tid);
  buf->put8(0); // no stacktrace, but required for compatibility with equivalent
                // Java event
  buf->putUtf8(name);
  buf->putUtf8(value);
  buf->putUtf8(unit);
  buf->putVar32(start, buf->offset() - start);
  flushIfNeeded(buf);
}

void Recording::writeDatadogProfilerConfig(
    Buffer *buf, long cpuInterval, long wallInterval, long allocInterval,
    long memleakInterval, long memleakCapacity, double memleakRatio,
    bool gcGenerations, int modeMask, const char *cpuEngine) {
  if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT -
                         (1 + 6 * MAX_VAR64_LENGTH + MAX_VAR32_LENGTH +
                          3 * MAX_STRING_LENGTH))) {
    return;
  }
  int start = buf->skip(1);
  buf->putVar64(T_DATADOG_PROFILER_CONFIG);
  buf->putVar64(_start_ticks);
  buf->put8(0);
  buf->putVar64(_tid);
  buf->putVar64(cpuInterval);
  buf->putVar64(wallInterval);
  buf->putVar64(allocInterval);
  buf->putVar64(memleakInterval);
  buf->putVar64(memleakCapacity);
  buf->put8(static_cast<int>(memleakRatio * 100));
  buf->put8(gcGenerations);
  buf->putVar32(modeMask);
  buf->putUtf8(PROFILER_VERSION);
  buf->putUtf8(cpuEngine);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::writeHeapUsage(Buffer *buf, long value, bool live) {
  int start = buf->skip(1);
  buf->putVar64(T_HEAP_USAGE);
  buf->putVar64(TSC::ticks());
  buf->putVar64(value);
  buf->put8(live);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::writeOsCpuInfo(Buffer *buf) {
  struct utsname u;
  if (uname(&u) != 0) {
    return;
  }

  char str[512];
  snprintf(str, sizeof(str) - 1, "uname: %s %s %s %s", u.sysname, u.release,
           u.version, u.machine);
  str[sizeof(str) - 1] = 0;

  flushIfNeeded(buf,
                RECORDING_BUFFER_LIMIT - (2 * strlen(str) + strlen(u.machine)));

  int start = buf->skip(5);
  buf->putVar64(T_OS_INFORMATION);
  buf->putVar64(_start_ticks);
  buf->putUtf8(str);
  buf->putVar32(start, buf->offset() - start);

  start = buf->skip(5);
  buf->putVar64(T_CPU_INFORMATION);
  buf->putVar64(_start_ticks);
  buf->putUtf8(u.machine);
  buf->putUtf8(OS::getCpuDescription(str, sizeof(str) - 1) ? str : "");
  buf->put8(1);
  buf->putVar64(_available_processors);
  buf->putVar64(_available_processors);
  buf->putVar32(start, buf->offset() - start);
  flushIfNeeded(buf);
}

void Recording::writeJvmInfo(Buffer *buf) {
  if (_agent_properties == NULL && !parseAgentProperties()) {
    return;
  }

  char *jvm_name = NULL;
  char *jvm_version = NULL;

  jvmtiEnv *jvmti = VM::jvmti();
  jvmti->GetSystemProperty("java.vm.name", &jvm_name);
  jvmti->GetSystemProperty("java.vm.version", &jvm_version);
  // Both strings are JVMTI-allocated on every path below; this owner releases
  // them on every exit, including the preflush abort and a cold output failure.
  struct OwnedProperties {
    jvmtiEnv *env;
    char *name;
    char *version;
    ~OwnedProperties() {
      env->Deallocate((unsigned char *)version);
      env->Deallocate((unsigned char *)name);
    }
  } owned{jvmti, jvm_name, jvm_version};

  if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - 5 * MAX_STRING_LENGTH)) {
    return;
  }
  int start = buf->skip(5);
  buf->putVar64(T_JVM_INFORMATION);
  buf->putVar64(_start_ticks);
  buf->putUtf8(jvm_name);
  buf->putUtf8(jvm_version);
  buf->putUtf8(_jvm_args != nullptr ? _jvm_args : "");
  buf->putUtf8(_jvm_flags != nullptr ? _jvm_flags : "");
  buf->putUtf8(_java_command != nullptr ? _java_command : "");
  buf->putVar64(OS::processStartTime());
  buf->putVar64(OS::processId());
  buf->putVar32(start, buf->offset() - start);
  flushIfNeeded(buf);
}

void Recording::writeSystemProperties(Buffer *buf) {
  jvmtiEnv *jvmti = VM::jvmti();
  jint count;
  char **keys;
  if (jvmti->GetSystemProperties(&count, &keys) != 0) {
    return;
  }

  // Every keys[] element is separately JVMTI-allocated: Deallocate(keys)
  // frees only the array. This owner releases every key and the array on
  // every exit, including a mid-iteration abort and a cold output failure.
  struct OwnedKeys {
    jvmtiEnv *env;
    jint count;
    char **keys;
    ~OwnedKeys() {
      for (jint i = 0; i < count; i++) {
        env->Deallocate((unsigned char *)keys[i]);
      }
      env->Deallocate((unsigned char *)keys);
    }
  } owned_keys{jvmti, count, keys};

  for (jint i = 0; i < count; i++) {
    char *key = keys[i];
    char *value = NULL;
    // Releases this iteration's value on every exit; OwnedKeys frees the key.
    struct OwnedValue {
      jvmtiEnv *env;
      char *&value;
      ~OwnedValue() {
        if (value != NULL) env->Deallocate((unsigned char *)value);
      }
    } owned_value{jvmti, value};
    if (jvmti->GetSystemProperty(key, &value) == 0) {
      if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - 2 * MAX_STRING_LENGTH)) {
        break;
      }
      int start = buf->skip(5);
      buf->putVar64(T_INITIAL_SYSTEM_PROPERTY);
      buf->putVar64(_start_ticks);
      buf->putUtf8(key);
      buf->putUtf8(value);
      buf->putVar32(start, buf->offset() - start);
    }
  }
  flushIfNeeded(buf);
}

void Recording::writeNativeLibraries(Buffer *buf) {
  if (_recorded_lib_count < 0)
    return;

  Libraries *libraries = Libraries::instance();
  const CodeCacheArray &native_libs = libraries->native_libs();
  int native_lib_count = native_libs.count();

  // Emit jdk.NativeLibrary events for newly loaded libraries.
  // CodeCacheArray::add() stores the pointer before advancing count(),
  // so all indices < native_lib_count are guaranteed non-NULL.
  for (int i = _recorded_lib_count; i < native_lib_count; i++) {
    CodeCache* lib = native_libs[i];

    if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - MAX_STRING_LENGTH)) return;
    int start = buf->skip(5);
    buf->putVar64(T_NATIVE_LIBRARY);
    buf->putVar64(_start_ticks);
    buf->putUtf8(lib->name());
    buf->putVar64((uintptr_t)lib->minAddress());
    buf->putVar64((uintptr_t)lib->maxAddress());
    buf->putUtf8(lib->hasBuildId() ? lib->buildId() : "");
    buf->putVar64((uintptr_t)lib->loadBias());
    buf->putVar32(start, buf->offset() - start);
    flushIfNeeded(buf);
  }

  _recorded_lib_count = native_lib_count;
}

int Recording::writeCpool(Buffer *buf, int *count_offset_in_cpool) {
  // Offset of the cpool start within the buffer. The header below is tiny and
  // flush-free, so the placeholder offset captured relative to this start is a
  // stable cpool-relative offset usable for a flush-safe back-patch by the
  // caller (mirrors the cpool SIZE patch).
  int cpool_start = buf->offset();
  buf->skip(5); // size will be patched later
  buf->putVar64(T_CPOOL);
  buf->putVar64(_start_ticks);
  buf->put8(0);
  buf->put8(0);
  buf->put8(1);
  // Constant pool count. We cannot precompute it: the Method/Class/Package/Symbol
  // pools are only fully populated as a side effect of writeStackTraces/writeMethods
  // (fillJavaMethodInfo), and empty variable pools are skipped entirely. Write a
  // 1-byte placeholder here and back-patch it flush-safe in the caller.
  *count_offset_in_cpool = buf->offset() - cpool_start;
  buf->put8(0);

  // Profiler::rotateDictsAndRun() rotates the three dictionaries before this
  // path runs, so classMap()->standby() returns an old-active snapshot stable
  // for the lifetime of writeCpool().
  // writeClasses() collects the COMPLETE class set from standby(): regular Java
  // classes are inserted into the new-active by fillJavaMethodInfo during
  // writeStackTraces/writeMethods, and those would not appear in the snapshot —
  // standby() captures the pre-rotation state which writeClasses extends.
  // One Lookup per dump: its raw frame cache holds this dump's answers (see
  // Lookup::_raw_method_cache), which the next dump's pinned classes can change.
  Lookup lookup(this, &_method_map, Profiler::instance()->classMap(), &_class_hidden);
  // CONSTANT pools: always non-empty, always emitted -> 5 sections.
  // writeThreads always emits: it inserts _tid unconditionally before checking.
  writeFrameTypes(buf);
  writeThreadStates(buf);
  writeExecutionModes(buf);
  writeLogLevels(buf);
  writeThreads(buf);
  int pool_count = 5;
  // processCallTraces() rotates the shared call-trace storage; a failed output skips it.
  if (!_output.good()) return pool_count;
  // VARIABLE pools: each returns 1 if emitted, 0 if empty (and thus skipped).
  pool_count += writeStackTraces(buf, &lookup);
  pool_count += writeMethods(buf, &lookup);
  pool_count += writeClasses(buf, &lookup);
  pool_count += writePackages(buf, &lookup);
  {
    // Must follow every pool that looks up a symbol: collect() adds the
    // unresolved entry only once all lookups ran. The scope frees the map before the next pools collect theirs.
    std::map<u32, const char *> symbols;
    lookup._symbols.collect(symbols);
    pool_count += writeConstantPoolSection(buf, T_SYMBOL, symbols);
  }
  pool_count += writeConstantPoolSection(
      buf, T_STRING, Profiler::instance()->stringLabelMap()->standby());
  pool_count += writeConstantPoolSection(
      buf, T_ATTRIBUTE_VALUE, Profiler::instance()->contextValueMap()->standby());
  flushIfNeeded(buf);
  return pool_count;
}

void Recording::writeFrameTypes(Buffer *buf) {
  buf->putVar32(T_FRAME_TYPE);
  buf->putVar32(8);
  buf->putVar32(FRAME_INTERPRETED);
  buf->putUtf8("Interpreted");
  buf->putVar32(FRAME_JIT_COMPILED);
  buf->putUtf8("JIT compiled");
  buf->putVar32(FRAME_INLINED);
  buf->putUtf8("Inlined");
  buf->putVar32(FRAME_NATIVE);
  buf->putUtf8("Native");
  buf->putVar32(FRAME_CPP);
  buf->putUtf8("C++");
  buf->putVar32(FRAME_KERNEL);
  buf->putUtf8("Kernel");
  buf->putVar32(FRAME_C1_COMPILED);
  buf->putUtf8("C1 compiled");
  buf->putVar32(FRAME_NATIVE_REMOTE);
  buf->putUtf8("Native (remote)");
  flushIfNeeded(buf);
}

void Recording::writeThreadStates(Buffer *buf) {
  buf->putVar64(T_THREAD_STATE);
  buf->put8(11);
  buf->put8(static_cast<int>(OSThreadState::UNKNOWN));
  buf->putUtf8("UNKNOWN");
  buf->put8(static_cast<int>(OSThreadState::NEW));
  buf->putUtf8("NEW");
  buf->put8(static_cast<int>(OSThreadState::RUNNABLE));
  buf->putUtf8("RUNNABLE");
  buf->put8(static_cast<int>(OSThreadState::MONITOR_WAIT));
  buf->putUtf8("CONTENDED");
  buf->put8(static_cast<int>(OSThreadState::CONDVAR_WAIT));
  buf->putUtf8("PARKED");
  buf->put8(static_cast<int>(OSThreadState::OBJECT_WAIT));
  buf->putUtf8("WAITING");
  buf->put8(static_cast<int>(OSThreadState::BREAKPOINTED));
  buf->putUtf8("BREAKPOINT");
  buf->put8(static_cast<int>(OSThreadState::SLEEPING));
  buf->putUtf8("SLEEPING");
  buf->put8(static_cast<int>(OSThreadState::TERMINATED));
  buf->putUtf8("TERMINATED");
  buf->put8(static_cast<int>(OSThreadState::SYSCALL));
  buf->putUtf8("SYSCALL");
  buf->put8(static_cast<int>(OSThreadState::IO_WAIT));
  buf->putUtf8("IO_WAIT");
  flushIfNeeded(buf);
}

void Recording::writeExecutionModes(Buffer *buf) {
  buf->putVar64(T_EXECUTION_MODE);
  buf->put8(6);
  buf->put8(static_cast<int>(ExecutionMode::UNKNOWN));
  buf->putUtf8("UNKNOWN");
  buf->put8(static_cast<int>(ExecutionMode::JAVA));
  buf->putUtf8("JAVA");
  buf->put8(static_cast<int>(ExecutionMode::JVM));
  buf->putUtf8("JVM");
  buf->put8(static_cast<int>(ExecutionMode::NATIVE));
  buf->putUtf8("NATIVE");
  buf->put8(static_cast<int>(ExecutionMode::SAFEPOINT));
  buf->putUtf8("SAFEPOINT");
  buf->put8(static_cast<int>(ExecutionMode::SYSCALL));
  buf->putUtf8("SYSCALL");
  flushIfNeeded(buf);
}

void Recording::writeThreads(Buffer *buf) {
  int old_index = _active_index.fetch_xor(1, std::memory_order_acq_rel);
  // After flip: new samples go into the new active set
  // We flush from old_index (the previous active set)

  std::unordered_set<int> threads(_archived_thread_ids.begin(), _archived_thread_ids.end());
  _archived_thread_ids.clear();
  _thread_table_overflow.store(0, std::memory_order_release);
  threads.insert(_tid);  // always present: the recording thread itself

  for (int i = 0; i < CONCURRENCY_LEVEL; ++i) {
    // Collect thread IDs from the fixed-size table into the main set
    _thread_ids[i][old_index].collect(threads);
    _thread_ids[i][old_index].clear();
  }

  // Each id lives in exactly one shard, so the shards hold no duplicates.
  size_t virtual_thread_count = 0;
  for (int i = 0; i < CONCURRENCY_LEVEL; ++i) virtual_thread_count += _virtual_threads[i].size();

  Profiler *profiler = Profiler::instance();
  ThreadInfo *t_info = &profiler->_thread_info;

  char name_buf[32];

  buf->putVar64(T_THREAD);
  buf->putVar64(threads.size() + virtual_thread_count);
  for (auto tid : threads) {
    const char *thread_name;
    jlong thread_id;
    std::pair<std::shared_ptr<std::string>, u64> info = t_info->get(tid);
    if (info.first) {
      thread_name = info.first->c_str();
      thread_id = info.second;
    } else {
      snprintf(name_buf, sizeof(name_buf), "[tid=%d]", tid);
      thread_name = name_buf;
      thread_id = 0;
    }

    int length = strlen(thread_name);
    int required = RECORDING_BUFFER_LIMIT -
                   (thread_id == 0 ? length + 1 : 2 * length) -
                   3 * 10; // 3x max varint length
    flushIfNeeded(buf, required);
    buf->putVar64(tid);
    buf->putUtf8(thread_name, length);
    buf->putVar64(tid);
    if (thread_id == 0) {
      buf->put8(0);
    } else {
      buf->putUtf8(thread_name, length);
    }
    buf->putVar64(thread_id);
    flushIfNeeded(buf);
  }
  for (int i = 0; i < CONCURRENCY_LEVEL; ++i) {
    for (auto &entry : _virtual_threads[i]) {
      const VirtualThreadName &name = entry.second;
      flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - static_cast<int>(name.length()) - 4 * 10);
      buf->putVar64(virtualThreadKey(entry.first));
      buf->put8(0);  // osName: null, as for an unnamed platform thread's javaName
      buf->putVar64(0);  // osThreadId
      buf->putUtf8(name.c_str(), name.length());
      buf->putVar64(entry.first);
      flushIfNeeded(buf);
    }
    // clear() keeps the bucket array; a burst would otherwise pin it for the whole recording.
    if (_virtual_threads[i].bucket_count() > VIRTUAL_THREAD_KEPT_BUCKETS) {
      VirtualThreadMap().swap(_virtual_threads[i]);
    } else {
      _virtual_threads[i].clear();
    }
  }
  _virtual_thread_count.store(0, std::memory_order_relaxed);
}

void Recording::writeStackTraceHeader(Buffer *buf, const CallTrace *trace,
                                     const MethodInfo *root) {
  buf->putVar64(trace->trace_id);
  if (root != nullptr) {
    bool truncated = trace->truncated ||
                     (root->_type < FRAME_NATIVE && !root->_is_entry);
    buf->put8(truncated);
  }
  buf->putVar64(trace->num_frames);
}

void Recording::writeStackTrace(Buffer *buf, CallTrace *trace, Lookup *lookup,
                                FlushFn flush, void *flush_ctx) {
  MethodInfo *root = nullptr;
  if (trace->num_frames > 0) {
    root = lookup->resolveMethod(trace->frames[trace->num_frames - 1]);
    root->_referenced = true;
  }
  writeStackTraceHeader(buf, trace, root);
  for (int i = 0; i < trace->num_frames; i++) {
    MethodInfo *mi = lookup->resolveMethod(trace->frames[i]);
    mi->_referenced = true;  // Mark method as referenced
    lookup->countUnresolvedFrame(mi);
    buf->putVar64(mi->_key);
    jint bci = trace->frames[i].bci;
    if (mi->_type < FRAME_NATIVE) {
      FrameTypeId type = FrameType::decode(bci);
      bci = FrameType::bci(bci);
      buf->putVar32(mi->getLineNumber(bci));
      buf->putVar32(bci);
      buf->put8(type);
    } else {
      buf->putVar32(0);
      buf->putVar32(bci);
      buf->put8(mi->_type);
    }
    flush(flush_ctx, buf);
  }
}

int Recording::writeStackTraces(Buffer *buf, Lookup *lookup) {
  // Reset all referenced flags before processing
  for (MethodMap::iterator it = _method_map.begin(); it != _method_map.end(); ++it) {
    it->second._referenced = false;
  }

  // Tracks how many traces were written so the empty pool can be skipped.
  // Note: even with zero traces, the methods marking pass below must still run
  // via processCallTraces, but no T_STACK_TRACE section is emitted in that case.
  int trace_count = 0;
  // Use safe trace processing with guaranteed lifetime during callback execution
  Profiler::instance()->processCallTraces([this, buf, lookup, &trace_count](const CallTraceSet& traces) {
    if (traces.empty()) {
      return;
    }
    trace_count = (int)traces.size();
    buf->putVar64(T_STACK_TRACE);
    buf->putVar64(traces.size());
    for (auto it = traces.begin(); it != traces.end(); ++it) {
      writeStackTrace(buf, *it, lookup,
                      [](void *rec, Buffer *b) { static_cast<Recording *>(rec)->flushIfNeeded(b); },
                      this);
      flushIfNeeded(buf);
    }
  });  // End of processCallTraces lambda
  return trace_count > 0 ? 1 : 0;
}

// Serializes one method-pool entry and clears its mark, so the next chunk
// re-resolves it (symbol/class ids are per-chunk).
static void writeMethodEntry(Buffer *buf, MethodInfo &mi) {
  mi._mark = false;
  buf->putVar64(mi._key);
  buf->putVar64(mi._class);
  buf->putVar64(mi._name);
  buf->putVar64(mi._sig);
  buf->putVar64(mi._modifiers);
  buf->put8(mi.isHidden());
}

int Recording::writeMethods(Buffer *buf, Lookup *lookup) {
  MethodMap *method_map = lookup->_method_map;

  u32 marked_count = 0;
  for (MethodMap::const_iterator it = method_map->begin();
       it != method_map->end(); ++it) {
    if (it->second._mark) {
      marked_count++;
    }
  }
  // Lookup::_unknown_method is deliberately not a map entry (see its
  // declaration), so the walk above cannot see it. It still has to be emitted:
  // writeStackTraces() wrote its _key for every frame that resolved to it, and a
  // _key absent from this pool is a dangling reference in the chunk.
  if (lookup->_unknown_method._mark) {
    marked_count++;
  }

  if (marked_count == 0) {
    return 0;
  }

  buf->putVar64(T_METHOD);
  buf->putVar64(marked_count);
  for (MethodMap::iterator it = method_map->begin(); it != method_map->end();
       ++it) {
    MethodInfo &mi = it->second;
    if (mi._mark) {
      writeMethodEntry(buf, mi);
      flushIfNeeded(buf);
    }
  }
  if (lookup->_unknown_method._mark) {
    writeMethodEntry(buf, lookup->_unknown_method);
    flushIfNeeded(buf);
  }
  return 1;
}

int Recording::writeClasses(Buffer *buf, Lookup *lookup) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  std::map<u32, const char *> classes;
  // standby() returns the dump buffer — the stable snapshot captured by
  // rotate() for this recording cycle.  No other thread writes to this
  // buffer after rotate() completes: rotate() drained all in-flight
  // cross-thread writers via waitForRefCountToClear() before returning.
  lookup->_classes->standby()->collect(classes);

  if (classes.empty()) {
    return 0;
  }

  buf->putVar64(T_CLASS);
  buf->putVar64(classes.size());
  for (std::map<u32, const char *>::const_iterator it = classes.begin();
       it != classes.end(); ++it) {
    const char *name = it->second;
    buf->putVar64(it->first);
    buf->putVar64(0); // classLoader
    buf->putVar64(lookup->getSymbol(name));
    buf->putVar64(lookup->getPackage(name));
    buf->putVar64(0); // access flags
    buf->put8(lookup->isClassHidden(it->first, name));
    flushIfNeeded(buf);
  }
  return 1;
}

int Recording::writePackages(Buffer *buf, Lookup *lookup) {
  std::map<u32, const char *> packages;
  lookup->_packages.collect(packages);

  if (packages.empty()) {
    return 0;
  }

  buf->putVar32(T_PACKAGE);
  buf->putVar32(packages.size());
  for (std::map<u32, const char *>::const_iterator it = packages.begin();
       it != packages.end(); ++it) {
    buf->putVar64(it->first);
    buf->putVar64(lookup->getSymbol(it->second));
    flushIfNeeded(buf);
  }
  return 1;
}

int Recording::writeConstantPoolSection(
    Buffer *buf, JfrType type, std::map<u32, const char *> &constants) {
  if (constants.empty()) {
    return 0;
  }
  flushIfNeeded(buf);
  buf->putVar64(type);
  buf->putVar64(constants.size());
  for (std::map<u32, const char *>::const_iterator it = constants.begin();
       it != constants.end(); ++it) {
    int length = strlen(it->second);
    // 5 is max varint length
    if (!flushIfNeeded(buf, RECORDING_BUFFER_LIMIT - length - 5)) return 0;
    buf->putVar64(it->first);
    buf->putUtf8(it->second, length);
  }
  return 1;
}

int Recording::writeConstantPoolSection(Buffer *buf, JfrType type,
                                        Dictionary *dictionary) {
  std::map<u32, const char *> constants;
  dictionary->collect(constants);
  return writeConstantPoolSection(buf, type, constants);
}

int Recording::writeConstantPoolSection(Buffer *buf, JfrType type,
                                        StringDictionaryBuffer *buffer) {
  std::map<u32, const char *> constants;
  buffer->collect(constants);
  return writeConstantPoolSection(buf, type, constants);
}

void Recording::writeLogLevels(Buffer *buf) {
  buf->putVar64(T_LOG_LEVEL);
  buf->putVar64(LOG_ERROR - LOG_TRACE + 1);
  for (int i = LOG_TRACE; i <= LOG_ERROR; i++) {
    buf->putVar32(i);
    buf->putUtf8(Log::LEVEL_NAME[i]);
    flushIfNeeded(buf);
  }
}

// __GLIBC__ reflects the headers the binary was compiled against, not the
// allocator actually serving malloc()/free() at runtime: LD_PRELOAD'ing
// tcmalloc or jemalloc replaces those symbols process-wide while leaving
// __GLIBC__ defined. mallinfo2() is not interposed by either replacement, so
// it would keep reporting glibc's own arena -- which sits idle in that case
// and returns near-empty, allocator-unrelated numbers instead of the live
// allocator's state.
//
// jemalloc exports mallctl(); tcmalloc exports tc_malloc_size(). Neither is
// a symbol glibc defines, so finding either via dlsym means malloc/free were
// interposed and mallinfo2() cannot be trusted.
//
// ASan and TSan builds are the same situation, known at compile time: their
// runtimes serve malloc()/free() from their own allocator and intercept
// mallinfo2(), which then reports all zeros. Neither runtime exports
// mallctl/tc_malloc_size, so the dlsym probe alone would miss them.
//
// Resolved once: the lookup result cannot change after process start, and the
// loader lock is not worth taking on every chunk flush. The sentinel is zero-
// initialized (no dynamic-init guard) and read/written with acquire/release,
// so a racing first caller can only repeat the same lookup. Flush path only,
// never signal context.
bool Recording::glibcMallocActive() {
#if defined(ASAN_ENABLED) || defined(TSAN_ENABLED)
  return false;
#else
  static int cached = 0; // 0 = unresolved, 1 = active, 2 = inactive
  int state = __atomic_load_n(&cached, __ATOMIC_ACQUIRE);
  if (state == 0) {
    bool active = dlsym(RTLD_DEFAULT, "mallctl") == nullptr &&
                  dlsym(RTLD_DEFAULT, "tc_malloc_size") == nullptr;
    state = active ? 1 : 2;
    __atomic_store_n(&cached, state, __ATOMIC_RELEASE);
  }
  return state == 1;
#endif
}

// Snapshot the process-wide malloc arena state from glibc's own accounting.
//
// This is NOT profiler memory. Free-but-held arena pages are mostly other
// subsystems' chunks stranded by interleaving, so they cannot be attributed to
// any profiler allocation -- reporting them separately keeps them out of the
// per-category figures while still making the allocator's overhead visible.
// The numbers also differ substantially between glibc, tcmalloc and jemalloc,
// which is exactly what a reader comparing allocators needs to see.
//
// Only safe on the flush path: mallinfo2() walks every arena taking each arena
// lock, so it is neither cheap nor async-signal-safe. Must never be reached
// from the sampling signal handler. Once per JFR chunk is negligible.
//
// Left unset (rather than published as zero) when a replacement allocator is
// active: see glibcMallocActive() above. Also left unset when the runtime
// allocator does not provide mallinfo2() (glibc < 2.33, musl, macOS) -- the
// symbol is resolved at runtime, so a build made against old headers still
// picks it up from a newer runtime glibc (see mallocInfo.cpp).
void Recording::updateMallocArenaStats() {
  _has_malloc_free_held = false;
  if (!glibcMallocActive()) {
    return;
  }
  MallocArenaInfo mi;
  if (!mallocArenaSnapshot(&mi)) {
    return;
  }
  // arena:    system memory held by glibc's arenas, summed per arena
  //           (glibc int_mallinfo: m->arena += av->system_mem) -- NOT just
  //           the main sbrk heap; non-main arenas live on their own mmap'd
  //           heaps, so arena growth tracks per-thread arenas too
  // uordblks: bytes currently handed out to callers
  // fordblks: bytes free but retained in the arenas -- the waste term
  // keepcost: the main arena's top chunk only (glibc sets it under
  //           `if (av == &main_arena)`), i.e. what malloc_trim could return;
  //           separating it distinguishes trim-threshold policy from genuine
  //           fragmentation, which trimming cannot reclaim
  // hblkhd:   bytes in mmap'd chunks, which are returned to the OS on free
  Counters::set(MALLOC_ARENA_BYTES, (long long)mi.arena);
  Counters::set(MALLOC_IN_USE_BYTES, (long long)mi.uordblks);
  Counters::set(MALLOC_FREE_HELD_BYTES, (long long)mi.fordblks);
  Counters::set(MALLOC_TRIMMABLE_BYTES, (long long)mi.keepcost);
  Counters::set(MALLOC_MMAP_BYTES, (long long)mi.hblkhd);
  // The arena warning rule reads the same fordblks value, so the chunk makes
  // only one mallinfo2() call.
  _malloc_free_held = (u64)mi.fordblks;
  _has_malloc_free_held = true;
}

ArenaWalkStatus Recording::gateStatus(bool fault_recovery, bool glibc_active,
                                      bool hugetlb) {
  if (!fault_recovery) {
    return ARENA_WALK_UNSUPPORTED_JVM;
  }
  if (!glibc_active) {
    return ARENA_WALK_REPLACED_ALLOCATOR;
  }
  if (hugetlb) {
    return ARENA_WALK_HUGETLB_TUNABLE;
  }
  return ARENA_WALK_OK;
}

// Runs once per chunk on the flush path. The walk reads arena memory only
// through SafeAccess, which needs the SIGSEGV handler that
// Profiler::setupSignalHandlers() installs.
void Recording::writeMallocArenaEvents(Buffer *buf) {
#if defined(__linux__) && defined(__GLIBC__)
  const bool reemit = _arena_reemit;

  ArenaWalkResult res;
  memset(&res, 0, sizeof(res));
  res.layoutIndex = -1;
  res.threadPrivateArenas = -1;
  res.status = gateStatus(Profiler::faultHandlersInstalled(),
                          glibcMallocActive(), _arena_inputs.hugetlbHeaps);
  if (res.status == ARENA_WALK_OK) {
    // mallopt() and glibc tunables can make the live arena limit differ from
    // the environment estimate, so only an absolute cap bounds the walk.
    MallocArenaWalker::walk(&res, 65536 + 64);
  }

  const long long max_heap = JVMSupport::maxHeapBytes();

  MallocArenaRuleInput in;
  in.walkOk = res.status == ARENA_WALK_OK;
  if (in.walkOk) {
    _arena_reemit = false;  // a failed walk keeps the re-emit armed for the next chunk
  }
  in.arenaCount = res.arenaCount;
  in.nonMainArenaBytes = res.nonMainBytes;
  in.hasFreeHeld = _has_malloc_free_held;
  in.freeHeldBytes = _malloc_free_held;
  in.cpuQuotaMilli = _arena_inputs.cpuQuotaMilli;
  in.memoryLimit = _arena_inputs.memoryLimit;
  in.maxHeap = max_heap;
  in.thresholdPercent = _args._arena_warn_percent;
  MallocArenaEvaluation eval = evaluateMallocArenaRule(in);

  const long long free_held =
      _has_malloc_free_held ? (long long)_malloc_free_held : -1;
  const char *status_name = arenaWalkStatusName(res.status);
  // _stop_ticks is already fixed here, so a fresh timestamp would fall outside the chunk.
  const u64 ticks = _start_ticks;

  MallocArenaStatsRecord stats;
  stats.arenaCount = res.arenaCount;
  stats.nonMainArenaBytes = (long long)res.nonMainBytes;
  stats.freeHeldBytes = free_held;
  stats.largestArenaBytes = (long long)res.largestBytes;
  stats.cpuQuotaMilli = (int)_arena_inputs.cpuQuotaMilli;
  stats.memoryLimit = _arena_inputs.memoryLimit;
  stats.maxHeap = max_heap;
  stats.walkStatus = status_name;
  MallocArenaEvents::writeStats(buf, ticks, stats);
  flushIfNeeded(buf);

  MallocArenaWarningState::Transition transition =
      _arena_warning.step(in.walkOk, eval.active, eval.measureBytes);
  if (transition == MallocArenaWarningState::NONE && reemit && in.walkOk &&
      _arena_warning.active()) {
    transition = _arena_warning.current();
  }
  if (transition == MallocArenaWarningState::NONE) {
    return;
  }

  const ArenaLayout *layout =
      res.layoutIndex >= 0 ? arenaLayoutAt(res.layoutIndex) : nullptr;
  MallocArenaWarningRecord warn;
  warn.arenaCount = res.arenaCount;
  warn.arenaLimit = (int)_arena_inputs.arenaLimit;
  warn.arenaLimitSource = _arena_inputs.arenaLimitSource;
  warn.onlineCpus = _arena_inputs.onlineCpus;
  warn.cpuQuotaMilli = (int)_arena_inputs.cpuQuotaMilli;
  warn.memoryLimit = _arena_inputs.memoryLimit;
  warn.memoryLimitSource = _arena_inputs.memoryLimitSource;
  warn.maxHeap = max_heap;
  warn.freeHeldBytes = free_held;
  warn.nonMainArenaBytes = (long long)res.nonMainBytes;
  warn.thresholdPercent = _args._arena_warn_percent;
  warn.threadPrivateArenas = res.threadPrivateArenas;
  warn.largestArenaBytes = (long long)res.largestBytes;
  warn.largestArenaMaxBytes = (long long)res.largestMaxBytes;
  warn.glibcVersion = _arena_inputs.glibcVersion;
  warn.layout = layout != nullptr ? layout->name : "";
  warn.walkStatus = status_name;
  warn.evaluation = eval;
  MallocArenaEvents::writeWarning(buf, ticks,
                                  MallocArenaWarningState::name(transition), warn);
  flushIfNeeded(buf);
#else
  (void)buf;
#endif
}

void Recording::capturePostFlushNativeMem() {
  for (int c = 0; c < NM_NUM_CATEGORIES; c++) {
    NativeMemCategory cat = (NativeMemCategory)c;
    _post_flush_live[c] = NativeMem::live(cat);
    _post_flush_max[c] = NativeMem::max(cat);
  }
  _has_post_flush = true;
  // Deliberately NOT NativeMem::sample(): that advances a 64-tick moving
  // average window, so calling it a second time per chunk would silently
  // redefine avg() as a 32-chunk mean. NATIVE_MEM_AVG_BYTES is refreshed here
  // too (to the unchanged avgTotal() from the last sample() tick, not
  // recomputed) purely so the three JNI-visible mirrors stay a coherent
  // triple -- callers must still be aware avg reflects the last sampled tick,
  // not this instant, since it cannot be advanced without a second
  // window-mutating sample().
  Counters::set(NATIVE_MEM_LIVE_BYTES, NativeMem::liveTotal());
  Counters::set(NATIVE_MEM_AVG_BYTES, NativeMem::avgTotal());
  Counters::set(NATIVE_MEM_MAX_BYTES, NativeMem::maxTotal());
}

void Recording::updateNativeMemStats() {
  // Refresh the moving-window averages and the observed total peak. Per-category
  // peaks are maintained precisely at allocation time, so they are not sampled
  // here; the total peak is bracketed instead (see writeNativeMem).
  NativeMem::sample();

  // Process-wide allocator state, sampled at the same instant as the
  // per-category figures so the two can be compared coherently.
  updateMallocArenaStats();

  // Mirror the totals into the flat counter table so they flow out through the
  // existing counter path (JFR T_DATADOG_COUNTER events and the JNI debug
  // counters). NATIVE_MEM_MAX_BYTES carries the upper bound on the total peak
  // (sum of precise per-category peaks); the observed sampled total and the
  // per-category values are emitted by writeNativeMem().
  Counters::set(NATIVE_MEM_LIVE_BYTES, NativeMem::liveTotal());
  Counters::set(NATIVE_MEM_AVG_BYTES, NativeMem::avgTotal());
  Counters::set(NATIVE_MEM_MAX_BYTES, NativeMem::maxTotal());
}

void Recording::writeNativeMem(Buffer *buf) {
  // Emit native-memory stats as counter events, reusing the counter event format
  // so they land alongside the totals without needing a dedicated event type or
  // a slot in the counter table.
  auto emit = [&](const char *label, long long value) {
    // Clamp to 0 before encoding: the value is serialized as an unsigned varint
    // (putVar64), so a negative live gauge would emit a huge value and corrupt
    // the counter stream. avg/max are already non-negative; live is clamped
    // here to match sample()/liveTotal().
    if (value < 0) {
      value = 0;
    }
    int start = buf->skip(1);
    buf->putVar64(T_DATADOG_COUNTER);
    buf->putVar64(_start_ticks);
    buf->putUtf8(label);
    buf->putVar64(value);
    writeEventSizePrefix(buf, start);
    flushIfNeeded(buf);
  };

  // Per-category live/avg/max, named "<metric>.<category>". The max here is the
  // precise per-category peak tracked at allocation time.
  for (int c = 0; c < NM_NUM_CATEGORIES; c++) {
    NativeMemCategory cat = (NativeMemCategory)c;
    const char *name = NativeMem::categoryName(cat);
    const struct {
      const char *prefix;
      long long value;
    } metrics[] = {
        {"native_mem_live_bytes.", NativeMem::live(cat)},
        {"native_mem_avg_bytes.", NativeMem::avg(cat)},
        {"native_mem_max_bytes.", NativeMem::max(cat)},
        // Measured allocator overhead on the live allocations -- rounding to
        // the size quantum plus the per-chunk header. Reported separately so
        // native_mem_live_bytes stays comparable to sizeof() arithmetic, and so
        // that reconciliation against RSS can add a measured figure instead of
        // multiplying by a factor derived from some other workload's
        // allocation-size mix. Zero for categories whose call sites still use
        // record() rather than recordAlloc().
        {"native_mem_chunk_overhead_bytes.", NativeMem::overhead(cat)},
    };
    for (const auto &m : metrics) {
      char label[64];
      snprintf(label, sizeof(label), "%s%s", m.prefix, name);
      emit(label, m.value);
    }
  }

  // State immediately after the PREVIOUS chunk's writeCpool(), which is the
  // only way to see what serialization itself costs -- the in-chunk values
  // above are necessarily sampled before it runs. Absent on the first chunk,
  // since no flush has happened yet.
  if (_has_post_flush) {
    for (int c = 0; c < NM_NUM_CATEGORIES; c++) {
      const char *name = NativeMem::categoryName((NativeMemCategory)c);
      char label[64];
      snprintf(label, sizeof(label), "native_mem_post_flush_live_bytes.%s", name);
      emit(label, _post_flush_live[c]);
      snprintf(label, sizeof(label), "native_mem_post_flush_max_bytes.%s", name);
      emit(label, _post_flush_max[c]);
    }
  }

  // NATIVE_MEM_MAX_BYTES already carries the upper bound on the total peak (sum
  // of precise per-category peaks); here we also emit the largest observed
  // sampled total (a non-atomic per-category sum; approximate).
  emit("native_mem_max_observed_total_bytes", NativeMem::maxTotalObserved());
}

void Recording::writeCounters(Buffer *buf) {
  long long *counters = Counters::getCounters();
  if (counters) {
    std::vector<const char *> names = Counters::describeCounters();
    for (size_t i = 0; i < names.size(); i++) {
      int start = buf->skip(1);
      buf->putVar64(T_DATADOG_COUNTER);
      buf->putVar64(_start_ticks);
      buf->putUtf8(names[i]);
      buf->putVar64(counters[Counters::address(i)]);
      writeEventSizePrefix(buf, start);
      flushIfNeeded(buf);
    }
  }
}

#ifdef DEBUG
void Recording::writeUnwindFailureEvent(Buffer *buf, u64 ticks, const char *kind,
                                       const char *name, u64 count) {
  // A 255-byte name plus the other fields needs a multi-byte event size.
  int start = buf->skip(MAX_VAR32_LENGTH);
  buf->putVar64(T_UNWIND_FAILURE);
  buf->putVar64(ticks);
  buf->putUtf8(kind);
  buf->putUtf8(name);
  buf->putVar64(count);
  buf->putVar32(start, buf->offset() - start);
}
#endif

void Recording::writeUnwindFailures(Buffer *buf) {
#ifdef DEBUG
  static UnwindFailures failures;
  UnwindStats::collectAndReset(failures);

  failures.forEach([&](UnwindFailureKind kind, const char *name, u64 count) {
    writeUnwindFailureEvent(buf, _start_ticks,
                            (kind & UNWIND_FAILURE_STUB) ? "stub" : "other",
                            name, count);
    flushIfNeeded(buf);
  });
#endif // DEBUG
}

void Recording::writeContextSnapshot(Buffer *buf, const Context &context) {
  buf->putVar64(context.spanId);
  buf->putVar64(context.rootSpanId);

  for (size_t i = 0; i < Profiler::instance()->numContextAttributes(); i++) {
    buf->putVar32(context.getTag(i));
  }
}

void Recording::writeCurrentContext(Buffer *buf) {
  u64 spanId = 0;
  u64 rootSpanId = 0;
  bool hasContext = ContextApi::get(spanId, rootSpanId);
  // spanId/rootSpanId are initialized to 0 above; ContextApi::get() only updates them
  // on success, so 0s are always written when there is no valid context.
  buf->putVar64(spanId);
  buf->putVar64(rootSpanId);

  size_t numAttrs = Profiler::instance()->numContextAttributes();
  ProfiledThread* thrd = hasContext ? ProfiledThread::current() : nullptr;
  for (size_t i = 0; i < numAttrs; i++) {
    buf->putVar32(thrd != nullptr ? thrd->getOtelTagEncoding(i) : 0);
  }
}

void Recording::writeEventSizePrefix(Buffer *buf, int start) {
  int size = buf->offset() - start;
  assert(size < MAX_JFR_EVENT_SIZE);
  buf->put8(start, size);
}

void Recording::writeSampleHeader(Buffer *buf, u64 type, int tid, u64 call_trace_id,
                                  u64 correlation_id, ExecutionEvent *event) {
  buf->putVar64(type);
  buf->putVar64(event->_sample_ticks != 0 ? event->_sample_ticks : TSC::ticks());
  buf->putVar64(tid);
  buf->putVar64(call_trace_id);
  buf->put8(static_cast<int>(event->_thread_state));
  buf->put8(static_cast<int>(event->_execution_mode));
  buf->putVar64(event->_weight);
  buf->putVar64(correlation_id);
}

void Recording::recordExecutionSample(Buffer *buf, int tid, u64 call_trace_id,
                                      u64 correlation_id,
                                      ExecutionEvent *event) {
  int start = buf->skip(1);
  writeSampleHeader(buf, T_EXECUTION_SAMPLE, tid, call_trace_id, correlation_id, event);
  writeCurrentContext(buf);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordMethodSample(Buffer *buf, int tid, u64 call_trace_id,
                                   u64 correlation_id,
                                   ExecutionEvent *event, const Context *context) {
  int start = buf->skip(1);
  writeSampleHeader(buf, T_METHOD_SAMPLE, tid, call_trace_id, correlation_id, event);
  if (context != nullptr) {
    writeContextSnapshot(buf, *context);
  } else {
    writeCurrentContext(buf);
  }
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordTaskBlock(Buffer *buf, u64 thread_key, TaskBlockEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_TASK_BLOCK);
  buf->putVar64(event->_start);
  buf->putVar64(event->_end - event->_start);
  buf->putVar64(thread_key);
  buf->putVar64(event->_blocker);
  buf->putVar64(event->_unblockingSpanId);
  buf->putVar64(event->_callTraceId);
  buf->put8(static_cast<int>(event->_observedBlockingState));
  buf->putVar32(event->_weight);
  writeContextSnapshot(buf, event->_ctx);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordWallClockEpoch(Buffer *buf, WallClockEpochEvent *event) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  _wall_epochs.insert_or_assign(event->_start_time, *event);
  int start = buf->skip(1);
  buf->putVar64(T_WALLCLOCK_SAMPLE_EPOCH);
  buf->putVar64(event->_start_time);
  buf->putVar64(event->_duration_millis);
  buf->putVar64(event->_num_samplable_threads);
  buf->putVar64(event->_num_successful_samples);
  buf->putVar64(event->_num_failed_samples);
  buf->putVar64(event->_num_exited_threads);
  buf->putVar64(event->_num_permission_denied);
  buf->putVar64(event->_num_suppressed_owned_block);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordTraceRoot(Buffer *buf, int tid, TraceRootEvent *event) {
  flushIfNeeded(buf);
  int start = buf->skip(1);
  buf->putVar64(T_ENDPOINT);
  buf->putVar64(TSC::ticks());
  buf->put8(0);
  buf->putVar32(tid);
  buf->put8(0);
  buf->putVar32(event->_label);
  buf->putVar32(event->_operation);
  buf->putVar64(event->_local_root_span_id);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordQueueTime(Buffer *buf, int tid, QueueTimeEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_QUEUE_TIME);
  buf->putVar64(event->_start);
  buf->putVar64(event->_end - event->_start);
  buf->putVar64(tid);
  buf->putVar64(event->_origin);
  buf->putVar64(event->_task);
  buf->putVar64(event->_scheduler);
  buf->putVar64(event->_queueType);
  buf->putVar64(event->_queueLength);
  writeCurrentContext(buf);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordAllocation(RecordingBuffer *buf, int tid,
                                 u64 call_trace_id, AllocEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_ALLOC);
  buf->putVar64(TSC::ticks());
  buf->putVar64(tid);
  buf->putVar64(call_trace_id);
  buf->putVar64(event->_id);
  buf->putVar64(event->_size);
  buf->putFloat(event->_weight);
  writeCurrentContext(buf);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordMallocSample(Buffer *buf, int tid, u64 call_trace_id,
                                   MallocEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_MALLOC);
  buf->putVar64(event->_start_time);
  buf->putVar64(tid);
  buf->putVar64(call_trace_id);
  buf->putVar64(event->_address);
  buf->putVar64(event->_size);
  buf->putFloat(event->_weight);
  writeCurrentContext(buf);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordNativeSocketSample(Buffer *buf, int tid, u64 call_trace_id,
                                         NativeSocketEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_NATIVE_SOCKET);
  buf->putVar64(event->_start_time);
  buf->putVar64(tid);
  buf->putVar64(call_trace_id);
  buf->putVar64(safeDuration(event->_start_time, event->_end_time));
  static const char* const kOpNames[] = {"SEND", "RECV", "WRITE", "READ"};
  buf->putUtf8(event->_operation < 4 ? kOpNames[event->_operation] : "UNKNOWN");
  buf->putUtf8(event->_remote_addr);
  buf->putVar64(event->_bytes);
  buf->putFloat(event->_weight);
  writeCurrentContext(buf);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordHeapLiveObject(Buffer *buf, int tid, u64 call_trace_id,
                                     ObjectLivenessEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_HEAP_LIVE_OBJECT);
  buf->putVar64(event->_start_time);
  buf->putVar32(tid);
  buf->putVar64(call_trace_id);
  buf->putVar32(event->_id);
  buf->putVar64(event->_age);
  buf->putVar64(event->_alloc._size);
  // the _alloc._size is 0 only when running in the lightweight mode, only
  // tracking surviving generations
  buf->putFloat(
      event->_alloc._size > 0
          ? ((event->_alloc._weight * event->_alloc._size) + event->_skipped) /
                event->_alloc._size
          : 0);
  // leak_tag and leak_tag_incarnation precede the context snapshot to match
  // the metadata field order (jfrMetadata.cpp: leakTag, leakTagIncarnation
  // are declared between weight and spanId, before || contextAttributes) - a
  // field written on the opposite side of writeContextSnapshot() than where
  // the metadata declares it makes every parser read it from the first
  // context-attribute byte.
  buf->putVar64(event->leak_tag);
  buf->putVar64((u64)event->leak_tag_incarnation);
  writeContextSnapshot(buf, event->_ctx);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

// Maps a chain root-kind byte (a jvmtiHeapReferenceKind value recorded when
// the chain's first hop was admitted) to a human-readable
// label for datadog.ReferenceChain's rootKind field - only the values
// the engine's admission callback can actually produce (a root reference's
// own jvmtiHeapReferenceKind, or JVMTI_HEAP_REFERENCE_STATIC_FIELD for the
// "referrer is a pre-tagged class" root-like case) have entries; anything else (including 0, root_kind's
// "not set" default) reports "unknown" rather than crashing on an
// out-of-range index.
//
// STACK_LOCAL (24) and JNI_LOCAL (25) are labeled "first_observed_via:..."
// rather than plain "stack_local"/"jni_local": both are evidence this object was reachable from a
// live frame/local handle at the moment a pass observed it, not a durable
// retention reason - the frame can pop or the handle can be freed the
// instant the pass ends, so "rooted by" would overstate what is actually
// known. Every other kind here is durable enough for the plain "rooted by"
// framing this field's name already implies.
static const char *rootKindName(u8 root_kind) {
  switch (root_kind) {
  case 8:
    return "static_field";
  case 21:
    return "jni_global";
  case 22:
    return "system_class";
  case 23:
    return "monitor";
  case 24:
    return "first_observed_via:stack_local";
  case 25:
    return "first_observed_via:jni_local";
  case 26:
    return "thread";
  case 27:
    return "other";
  default:
    return "unknown";
  }
}

void Recording::recordReferenceChain(Buffer *buf, ReferenceChainEvent *event) {
  // event->_hops' length is bounded only by the frontier table's capacity
  // (tens of thousands of entries) - NOT by
  // MAX_JFR_EVENT_SIZE, so this event cannot use writeEventSizePrefix()'s
  // single-byte size field (its assert(size < MAX_JFR_EVENT_SIZE) is
  // compiled out in release builds, making an oversize chain a silent
  // corrupt size byte rather than a caught bug) nor rely on the trailing
  // flushIfNeeded(buf) every fixed-size event above uses (that only flushes
  // *after* already writing past the buffer). Truncate to
  // MAX_REFERENCE_CHAIN_EVENT_HOPS (that constant's own comment) and
  // reserve room for the truncated worst case up front instead.
  u32 chain_size = (u32)event->_hops.size();
  u32 emitted_size = chain_size < (u32)MAX_REFERENCE_CHAIN_EVENT_HOPS
                          ? chain_size
                          : (u32)MAX_REFERENCE_CHAIN_EVENT_HOPS;

  // rootKindName() never returns a string longer than
  // "first_observed_via:stack_local" (31 bytes) - reserve a fixed, generous
  // 32 bytes for its putUtf8() length prefix + payload rather than computing
  // strlen() up front.
  const char *root_kind_name = rootKindName(event->_root_kind);
  // Per-hop edge labels: hop[i].edge_label describes the hop into hop[i],
  // so truncation that keeps the FIRST emitted_size hops keeps their labels
  // aligned too. Labels are all-or-none (see ReferenceChainHop), so a single
  // empty label in the emitted range degrades the count to 0.
  u32 labeled = 0;
  for (u32 i = 0; i < emitted_size; i++) {
    labeled += event->_hops[i].edge_label.empty() ? 0u : 1u;
  }
  const u32 edge_count = labeled == emitted_size ? emitted_size : 0u;
  // Clamped to MAX_REFERENCE_CHAIN_EDGE_LABEL at the write site below (via
  // strnlen) rather than trusted from the producer - the same "do not trust
  // an upstream cap" defense this function applies to the chain length, so
  // the reservation below stays an upper bound regardless of what the
  // producer hands it. Reserving through the same constants
  // MAX_REFERENCE_CHAIN_EVENT_HOPS is derived from keeps the reservation and
  // the truncation cap from drifting apart; reserving the full per-hop label
  // bytes even when labels are absent (edge_count == 0) can only flush the
  // buffer earlier, never underflow it.
  if (!flushIfNeeded(
          buf, RECORDING_BUFFER_LIMIT -
                   (REFERENCE_CHAIN_EVENT_FIXED_BYTES +
                    (int)emitted_size * REFERENCE_CHAIN_EVENT_PER_HOP_BYTES))) {
    // The failed flush retained the buffer's bytes; aborting is the only way
    // to avoid appending past that preserved range and overflowing.
    return;
  }

  // Multi-byte size prefix (like writeDatadogSetting() above), not
  // writeEventSizePrefix()'s single byte - this event's size can exceed
  // MAX_JFR_EVENT_SIZE (255) once the chain is more than a few dozen hops.
  int start = buf->skip(MAX_VAR32_LENGTH);
  buf->putVar64(T_REFERENCE_CHAIN);
  buf->putVar64(event->_start_time);
  buf->putVar64(event->_target_tag);
  buf->putVar64((u64)event->_leak_tag_incarnation);
  buf->putVar32(event->_depth);
  buf->putUtf8(root_kind_name);
  // Original (pre-truncation) chain length, so a consumer can tell a full
  // chain (totalHops == chain.length) from a silently truncated one -
  // mirrors ReferenceChainAbandonedEvent's "no silent truncation" design.
  buf->putVar32(chain_size);
  // T_CLASS array field (F_CPOOL|F_ARRAY, jfrMetadata.cpp) - each entry is a
  // StringDictionary class id, same encoding as a scalar objectClass field
  // (e.g. recordAllocation() above), just repeated `count` times.
  buf->putVar32(emitted_size);
  for (u32 i = 0; i < emitted_size; i++) {
    buf->putVar32(event->_hops[i].klass_id);
  }
  // Edges array, LAST so its metadata position (after "chain", jfrMetadata.cpp)
  // matches the write order. The labels pair with the chain's element order
  // (see edge_count above); a count of 0 means label collection never ran
  // for this event.
  buf->putVar32(edge_count);
  for (u32 i = 0; i < edge_count; i++) {
    const std::string &label = event->_hops[i].edge_label;
    buf->putUtf8(label.c_str(),
                 (u32)strnlen(label.c_str(), MAX_REFERENCE_CHAIN_EDGE_LABEL));
  }
  buf->putVar32(start, (u32)(buf->offset() - start));
  flushIfNeeded(buf);
}

void Recording::recordReferenceChainAbandoned(
    Buffer *buf, ReferenceChainAbandonedEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_REFERENCE_CHAIN_ABANDONED);
  buf->putVar64(event->_start_time);
  // Indexed by SearchAbandonReason, including its internal RECORDING_END value.
  // Keep that slot so ROOT_ENUM_ERROR stays at its enum index; recording stop
  // does not enqueue an event for RECORDING_END.
  static const char *const kReasons[] = {"none", "frontier_cap", "ttl",
                                         "canary_stuck", "unknown",
                                         "root_enum_error"};
  static_assert(SearchAbandonReason::RECORDING_END == 4 &&
                        SearchAbandonReason::ROOT_ENUM_ERROR ==
                            sizeof(kReasons) / sizeof(kReasons[0]) - 1,
                "kReasons is positionally indexed by SearchAbandonReason");
  buf->putUtf8(event->_reason < sizeof(kReasons) / sizeof(kReasons[0])
                   ? kReasons[event->_reason]
                   : "unknown");
  buf->putVar32(event->_passes_run);
  buf->putVar32(event->_frontier_size);
  buf->putVar32(event->_hop_cap);
  buf->putVar32(event->_budget);
  buf->putVar64(event->_ttl_ms);
  buf->putVar64(event->_elapsed_ns / 1000000);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordMonitorBlocked(Buffer *buf, int tid, u64 call_trace_id,
                                     LockEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_MONITOR_ENTER);
  buf->putVar64(event->_start_time);
  buf->putVar64(safeDuration(event->_start_time, event->_end_time));
  buf->putVar64(tid);
  buf->putVar64(call_trace_id);
  buf->putVar64(event->_id);
  buf->put8(0);
  buf->putVar64(event->_address);
  writeCurrentContext(buf);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordThreadPark(Buffer *buf, int tid, u64 call_trace_id,
                                 LockEvent *event) {
  int start = buf->skip(1);
  buf->putVar64(T_THREAD_PARK);
  buf->putVar64(event->_start_time);
  buf->putVar64(safeDuration(event->_start_time, event->_end_time));
  buf->putVar64(tid);
  buf->putVar64(call_trace_id);
  buf->putVar64(event->_id);
  buf->putVar64(event->_timeout);
  buf->putVar64(MIN_JLONG);
  buf->putVar64(event->_address);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

void Recording::recordCpuLoad(Buffer *buf, float proc_user, float proc_system,
                              float machine_total) {
  int start = buf->skip(1);
  buf->putVar64(T_CPU_LOAD);
  buf->putVar64(TSC::ticks());
  buf->putFloat(proc_user);
  buf->putFloat(proc_system);
  buf->putFloat(machine_total);
  writeEventSizePrefix(buf, start);
  flushIfNeeded(buf);
}

// assumption is that we hold the lock (with lock_index)
bool Recording::addThread(int lock_index, int tid) {
    int active = _active_index.load(std::memory_order_acquire);
    if (_thread_ids[lock_index][active].insert(tid)) return true;
    if (tid != 0) _thread_table_overflow.fetch_or(1U << lock_index, std::memory_order_release);
    return false;
}

int Recording::virtualThreadShard(u64 java_thread_id) {
  // Fibonacci hashing: the top 4 bits of the product depend on every id bit.
  static_assert(CONCURRENCY_LEVEL == 16, "the shard index takes the top 4 bits");
  return static_cast<int>((java_thread_id * 0x9E3779B97F4A7C15ULL) >> 60);
}

bool Recording::addVirtualThread(const VirtualThreadIdentity &identity) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  u64 id = identity.java_thread_id;
  if (id == 0 || id >= MAX_VIRTUAL_THREAD_ID) return false;
  int shard = virtualThreadShard(id);
  // Blocking is legal: only TaskBlock recording on JNI/JVMTI threads calls this, never a
  // signal handler or malloc hook, and the shard lock is a leaf lock.
  ExclusiveLockGuard guard(&_virtual_thread_locks[shard]);
  VirtualThreadMap &threads = _virtual_threads[shard];
  if (threads.find(id) != threads.end()) return true;
  // Claim a slot first so concurrent shards never exceed the capacity. Relaxed: the counter
  // guards no data; writeThreads() resets it under the exclusive _rec_lock.
  if (_virtual_thread_count.fetch_add(1, std::memory_order_relaxed) >= VIRTUAL_THREAD_POOL_CAPACITY) {
    _virtual_thread_count.fetch_sub(1, std::memory_order_relaxed);
    Counters::increment(TASK_BLOCK_VIRTUAL_THREAD_POOL_FULL);
    return false;
  }
  size_t max_length = static_cast<size_t>(MAX_STRING_LENGTH);
  size_t length = identity.name_length < max_length ? identity.name_length : max_length;
  threads.emplace(id, VirtualThreadName(identity.name != nullptr ? identity.name : "",
                                        identity.name != nullptr ? length : 0));
  return true;
}

bool Recording::recoverThreadTableCapacity() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  u32 overflow = _thread_table_overflow.load(std::memory_order_acquire);
  if (overflow == 0) return false;
  int active = _active_index.load(std::memory_order_acquire);
  std::unordered_set<int> threads;
  for (int i = 0; i < CONCURRENCY_LEVEL; ++i) {
    if (overflow & (1U << i)) _thread_ids[i][active].collect(threads);
  }
  // Allocation completes before any table is cleared, preserving every existing event reference.
  _archived_thread_ids.insert(_archived_thread_ids.end(), threads.begin(), threads.end());
  for (int i = 0; i < CONCURRENCY_LEVEL; ++i) {
    if (overflow & (1U << i)) _thread_ids[i][active].clear();
  }
  _thread_table_overflow.store(0, std::memory_order_release);
  return true;
}

bool FlightRecorder::recoverThreadTableCapacity() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  ExclusiveLockGuard locker(&_rec_lock);
  return _rec != nullptr && _rec->recoverThreadTableCapacity();
}

Error FlightRecorder::start(Arguments &args, bool reset) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  ExclusiveLockGuard locker(&_rec_lock);
  if (_rec != nullptr || _uncertain_create_fd >= 0) {
    return Error("Previous recording output is still owned");
  }
  const char *file = args.file();
  if (file == NULL || file[0] == 0) {
    _filename = "";
    return Error("Flight Recorder output file is not specified");
  }
  _filename = file;
  args.save(_args);

  TSC::enable(args._clock);

  Error ret = newRecording(reset);
  return ret;
}

Error FlightRecorder::newRecording(bool reset) {
  int fd =
      open(_filename.c_str(), O_CREAT | O_RDWR | (reset ? O_TRUNC : 0), 0644);
  if (fd == -1) {
    return Error("Could not open Flight Recorder output file");
  }

  Recording* rec = new Recording(fd, _args);
  if (!rec->outputGood()) {
    delete rec;
    if (close(fd) != 0) _uncertain_create_fd = fd;
    return Error("Could not initialize complete Flight Recorder output");
  }
  _rec = rec;
  // The Recording embeds the JFR RecordingBuffer array and the cpu-monitor
  // buffer, so its allocation size is the profiler's JFR buffer footprint.
  NativeMem::record(NM_JFR_BUFFERS, (long long)sizeof(Recording));
  return Error::OK;
}

bool FlightRecorder::outputQuarantined() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  SharedLockGuard locker(&_rec_lock);
  return _uncertain_create_fd >= 0 || (_rec != nullptr && !_rec->outputGood());
}

Error FlightRecorder::stop() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  ExclusiveLockGuard locker(&_rec_lock);
  Recording* rec = _rec;
  if (rec != nullptr) {
    if (rec->finishChunk(true) < 0) {
      return Error("Incomplete recording output retained; restart refused");
    }
    RecordingOutput::Delivery delivery = rec->closeOutput();
    if (!delivery) return Error("Recording close incomplete; ownership retained");
    Counters::increment(JFR_DELIVERIES_CERTIFIED);
    TEST_LOG("JFR stop delivery custody: recording=%llu first_chunk=%llu last_chunk=%llu bytes=%llu inherited_prefix_bytes=%llu (not receiving credit)",
             (unsigned long long)delivery.recording_id,
             (unsigned long long)delivery.first_chunk,
             (unsigned long long)delivery.last_chunk,
             (unsigned long long)delivery.bytes,
             (unsigned long long)delivery.inherited_prefix_bytes);
    // NULL first, deallocate later. Failed output remains owned above.
    _rec = nullptr;
    // Decrement AFTER delete: ~Recording() runs finishChunk(), which emits the
    // native-memory counters for the final chunk. The Recording buffers are
    // still live during that serialization, so account the free only once it
    // has actually happened.
    delete rec;
    NativeMem::record(NM_JFR_BUFFERS, -(long long)sizeof(Recording));
  }
  return Error::OK;
}

Error FlightRecorder::dump(const char *filename, const int length) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  assert(length >= 0);
  ExclusiveLockGuard locker(&_rec_lock);
  Recording* rec = _rec;
  if (rec != nullptr) {
    if (_filename.length() != static_cast<size_t>(length) ||
        strncmp(filename, _filename.c_str(), length) != 0) {
      // if the filename to dump the recording to is specified move the current
      // working file there
      if (!rec->outputGood()) return Error("Incomplete recording output is still owned");
      int copy_fd = open(filename, O_CREAT | O_RDWR, 0644);
      if (copy_fd == -1) {
        return Error("Could not open recording file for dump");
      }
      if (!rec->prepareDumpTarget(copy_fd)) {
        rec->_output.closeTarget(copy_fd);
        return Error("Could not qualify recording dump destination");
      }
      RecordingOutput::Delivery delivery = rec->switchChunk(copy_fd);
      if (!delivery) return Error("Incomplete recording delivery; source bytes retained");
      Counters::increment(JFR_DELIVERIES_CERTIFIED);
      TEST_LOG("JFR delivery custody: recording=%llu first_chunk=%llu last_chunk=%llu bytes=%llu inherited_prefix_bytes=%llu (not receiving credit)",
               (unsigned long long)delivery.recording_id,
               (unsigned long long)delivery.first_chunk,
               (unsigned long long)delivery.last_chunk,
               (unsigned long long)delivery.bytes,
               (unsigned long long)delivery.inherited_prefix_bytes);
      if (delivery.continuation_failed) return Error("Recording delivered; continuing the recording failed");
      return Error::OK;
    }
    return Error(
      "Can not dump recording to itself. Provide a different file name!");
  }
  return Error("No active recording");
}

bool FlightRecorder::wallClockEpoch(int lock_index, WallClockEpochEvent *event) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  SharedLockGuard locker(&_rec_lock);
  if (_rec == nullptr || !_rec->outputGood()) return false;
  _rec->recordWallClockEpoch(_rec->buffer(lock_index), event);
  return _rec->wallEpochPruneDue();
}

void FlightRecorder::pruneWallEpochs(const WallClockBlockTracker::EpochStarts& pending) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  SharedLockGuard locker(&_rec_lock);
  if (_rec != nullptr) _rec->pruneWallEpochs(pending);
}

void FlightRecorder::recordTraceRoot(int lock_index, int tid,
                                     TraceRootEvent *event) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      Buffer *buf = rec->buffer(lock_index);
      rec->recordTraceRoot(buf, tid, event);
    }
  }
}

void FlightRecorder::recordQueueTime(int lock_index, int tid,
                                     QueueTimeEvent *event) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      Buffer *buf = rec->buffer(lock_index);
      rec->recordQueueTime(buf, tid, event);
    }
  }
}

bool FlightRecorder::recordTaskBlock(int lock_index, int tid,
                                     TaskBlockEvent *event
                                     TASK_BLOCK_DIAGNOSTIC_ONLY(, const TaskBlockDiagnosticRecord* diagnostic, TaskBlockStage* rejection)) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (!locker.ownsLock()) {
    TASK_BLOCK_REJECTION(REJECT_RECORDER_SHARED_LOCK, diagnostic, lock_index, rejection);
    return false;
  }
  Recording* rec = _rec;
  if (rec == nullptr) {
    TASK_BLOCK_REJECTION(REJECT_NO_RECORDING, diagnostic, 0, rejection);
    return false;
  }
  if (!rec->outputGood()) return false;
  Buffer *buf = rec->buffer(lock_index);
  const VirtualThreadIdentity *virtual_thread = event->_virtualThread;
  // Thread admission must precede bytes that reference this chunk's thread pool.
  bool admitted = virtual_thread != nullptr
                      ? rec->addVirtualThread(*virtual_thread)
                      : rec->addThread(lock_index, tid);
  if (!admitted) {
    TASK_BLOCK_REJECTION(REJECT_EVENT_THREAD_ADMISSION, diagnostic, tid, rejection);
    return false;
  }
  TASK_BLOCK_DIAGNOSTIC(BUFFER_SERIALIZATION_BEGIN, diagnostic, lock_index);
  rec->recordTaskBlock(buf,
                       virtual_thread != nullptr
                           ? Recording::virtualThreadKey(virtual_thread->java_thread_id)
                           : static_cast<u64>(tid),
                       event);
  TASK_BLOCK_DIAGNOSTIC(BUFFER_ACCEPTED, diagnostic, lock_index);
  return rec->outputGood();
}

void FlightRecorder::recordDatadogSetting(int lock_index, int length,
                                          const char *name, const char *value,
                                          const char *unit) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      Buffer *buf = rec->buffer(lock_index);
      rec->writeDatadogSetting(buf, length, name, value, unit);
    }
  }
}

void FlightRecorder::recordHeapUsage(int lock_index, long value, bool live) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      Buffer *buf = rec->buffer(lock_index);
      rec->writeHeapUsage(buf, value, live);
    }
  }
}

void FlightRecorder::recordReferenceChainAbandoned(
    int lock_index, ReferenceChainAbandonedEvent *event) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      Buffer *buf = rec->buffer(lock_index);
      rec->recordReferenceChainAbandoned(buf, event);
    }
  }
}

void FlightRecorder::recordReferenceChain(int lock_index,
                                          ReferenceChainEvent *event) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      Buffer *buf = rec->buffer(lock_index);
      rec->recordReferenceChain(buf, event);
    }
  }
}

bool FlightRecorder::recordEvent(int lock_index, int tid, u64 call_trace_id,
                                 int event_type, Event *event) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      RecordingBuffer *buf = rec->buffer(lock_index);
      switch (event_type) {
      case BCI_CPU:
          rec->recordExecutionSample(buf, tid, call_trace_id, 0,
                                     (ExecutionEvent *)event);
          break;
        case BCI_WALL:
          rec->recordMethodSample(buf, tid, call_trace_id, 0,
                                  (ExecutionEvent *)event);
          break;
        case BCI_ALLOC:
          rec->recordAllocation(buf, tid, call_trace_id, (AllocEvent *)event);
          break;
        case BCI_LIVENESS:
          rec->recordHeapLiveObject(buf, tid, call_trace_id,
                                    (ObjectLivenessEvent *)event);
          break;
        case BCI_LOCK:
          rec->recordMonitorBlocked(buf, tid, call_trace_id, (LockEvent *)event);
          break;
        case BCI_PARK:
          rec->recordThreadPark(buf, tid, call_trace_id, (LockEvent *)event);
          break;
        case BCI_NATIVE_MALLOC:
          rec->recordMallocSample(buf, tid, call_trace_id, (MallocEvent *)event);
          break;
        case BCI_NATIVE_SOCKET:
          rec->recordNativeSocketSample(buf, tid, call_trace_id, (NativeSocketEvent *)event);
          break;
        default:
          return false;
        }
        rec->flushIfNeeded(buf);
        rec->addThread(lock_index, tid);
        return rec->outputGood();
      }
  } else {
    Counters::increment(SAMPLES_DROPPED_REC_LOCK);
  }
  return false;
}

bool FlightRecorder::recordWallSample(int lock_index, int tid, u64 call_trace_id,
                                      ExecutionEvent *event, const Context &context) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (!locker.ownsLock()) {
    Counters::increment(SAMPLES_DROPPED_REC_LOCK);
    return false;
  }
  Recording* rec = _rec;
  if (rec == nullptr || !rec->outputGood()) return false;
  // A retained tail must keep its weight if eventThread cannot enter this chunk.
  if (!rec->addThread(lock_index, tid)) return false;
  RecordingBuffer* buf = rec->buffer(lock_index);
  rec->recordMethodSample(buf, tid, call_trace_id, 0, event, &context);
  rec->flushIfNeeded(buf);
  return rec->outputGood();
}

bool FlightRecorder::recordEventDelegated(int lock_index, int tid,
                                          u64 correlation_id, int event_type,
                                          Event *event) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      RecordingBuffer *buf = rec->buffer(lock_index);
      switch (event_type) {
        case BCI_CPU:
          rec->recordExecutionSample(buf, tid, 0, correlation_id,
                                     (ExecutionEvent *)event);
          break;
        case BCI_WALL:
          rec->recordMethodSample(buf, tid, 0, correlation_id,
                                  (ExecutionEvent *)event);
          break;
        default:
          // Delegation is only wired for CPU/wall samples in v1.
          return false;
      }
      rec->flushIfNeeded(buf);
      rec->addThread(lock_index, tid);
      return rec->outputGood();
    }
  } else {
    Counters::increment(SAMPLES_DROPPED_REC_LOCK);
  }
  return false;
}

void FlightRecorder::recordLog(LogLevel level, const char *message,
                               size_t len) {
  OptionalSharedLockGuard locker(&_rec_lock);
  if (locker.ownsLock()) {
    Recording* rec = _rec;
    if (rec != nullptr && rec->outputGood()) {
      if (len > MAX_STRING_LENGTH)
        len = MAX_STRING_LENGTH;
      // cppcheck-suppress obsoleteFunctions
      Buffer *buf = (Buffer *)alloca(len + 40);
      buf->reset();

      int start = buf->skip(5);
      buf->putVar64(T_LOG);
      buf->putVar64(TSC::ticks());
      buf->putVar64(level);
      buf->putUtf8(message, len);
      buf->putVar32(start, buf->offset() - start);
      _rec->flush(buf);
    }
  }
}
