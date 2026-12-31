/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _CODECACHE_H
#define _CODECACHE_H

#include "common.h"
#include "counters.h"
#include "dwarf.h"
#include "mallocFootprint.h"
#include "nativeMem.h"
#include "memoryAccess.h"
#include "utils.h"

#include <atomic>
#include <jvmti.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#define NO_MIN_ADDRESS ((const void *)-1)
#define NO_MAX_ADDRESS ((const void *)0)

typedef bool (*NamePredicate)(const char *name);

const int INITIAL_CODE_CACHE_CAPACITY = 1000;
const int MAX_NATIVE_LIBS = 2048;

enum ImportId {
  im_dlopen,
  im_pthread_create,
  im_pthread_exit,
  im_pthread_setspecific,
  im_poll,
  im_malloc,
  im_calloc,
  im_realloc,
  im_free,
  im_posix_memalign,
  im_aligned_alloc,
  im_sigaction,
  im_send,
  im_recv,
  im_write,
  im_read,
  NUM_IMPORTS
};

enum ImportType {
    PRIMARY,
    SECONDARY,
    NUM_IMPORT_TYPES
};

enum Mark {
    MARK_VM_RUNTIME = 1,
    MARK_INTERPRETER = 2,
    MARK_COMPILER_ENTRY = 3,
    MARK_JAVA_PROFILER = 4, // java-profiler internals such as native hooks.
    MARK_THREAD_ENTRY = 5,   // Thread entry points (thread_native_entry, JavaThread::, etc.)
    MARK_CONT_RUNTIME = 6,   // Continuation freeze/thaw runtime (bases, Config<...> instances, entries)
};

// MARK_CONT_RUNTIME only annotates a frame: it keeps its symbol and native
// walks continue through it, unlike the marks that end or redirect a walk.
static inline bool isWalkControlMark(char mark) {
    return mark != 0 && mark != MARK_CONT_RUNTIME;
}

class NativeFunc {
private:
  short _lib_index;
  char _mark;
  char _reserved;
  char _name[0];

  static NativeFunc *from(const char *name) {
    return (NativeFunc *)(name - sizeof(NativeFunc));
  }

public:
  static char *create(const char *name, short lib_index);
  static void destroy(char *name);

  // Size of the heap allocation backing a name string produced by create().
  // This is the single source of truth for that size: create() allocates
  // exactly allocSize(name) bytes, and memoryUsage() accounts for it. 0 if null.
  static size_t allocSize(const char *name) {
    if (name == nullptr) {
      return 0;
    }
    return align_up(sizeof(NativeFunc) + 1 + strlen(name), sizeof(NativeFunc *));
  }

  // Allocator overhead on that allocation -- rounding to the size quantum plus
  // the per-chunk header, measured rather than assumed. Lives here because only
  // NativeFunc knows the real allocation base: `name` points *into* the block at
  // offset sizeof(NativeFunc), so querying the allocator with `name` itself
  // would be undefined. 0 if null.
  static size_t nameOverhead(const char *name) {
    if (name == nullptr) {
      return 0;
    }
    return MallocFootprint::overheadOf(from(name), allocSize(name));
  }

  static short libIndex(const char *name) {
    if (name == nullptr) {
      return -1;
    }
    NativeFunc* func = from(name);
    if (!is_aligned(func, sizeof(func))) {
      return -1;
    }
    return func->_lib_index;
  }

  template <MemoryAccess access>
  static bool is_marked(const char *name) {
    return read_mark<access>(name) != 0;
  }

  // SAFE_ACCESS reads through SafeAccess; DIRECT_ACCESS is a plain load for
  // callers inside a sigsetjmp window (asserted in debug builds).
  template <MemoryAccess access>
  static char read_mark(const char* name);

  static void set_mark(const char* name, char value) {
    if (name == nullptr) {
      return;
    }
    NativeFunc* func = from(name);
    if (!is_aligned(func, sizeof(func))) {
      return;
    }
    func->_mark = value;
  }
};

class CodeBlob {
public:
  const void *_start;
  const void *_end;
  char *_name;

  static int comparator(const void *c1, const void *c2) {
    CodeBlob *cb1 = (CodeBlob *)c1;
    CodeBlob *cb2 = (CodeBlob *)c2;
    if (cb1->_start < cb2->_start) {
      return -1;
    } else if (cb1->_start > cb2->_start) {
      return 1;
    } else if (cb1->_end == cb2->_end) {
      return 0;
    } else {
      return cb1->_end > cb2->_end ? -1 : 1;
    }
  }
};

class CodeCache {
private:
  char *_name;
  short _lib_index;
  const void *_min_address;
  const void *_max_address;
  const char *_text_base;
  const char* _image_base;

  unsigned int _plt_offset;
  unsigned int _plt_size;

  // Build-ID and load bias for remote symbolication
  char *_build_id;           // GNU build-id (hex string, null if not available)
  size_t _build_id_len;      // Build-id length in bytes (raw, not hex string length)
  uintptr_t _load_bias;      // Load bias (image_base - file_base address)
  u64 _file_id;              // Backing file identity, see makeFileId(); 0 if unknown
  u64 _image_fingerprint;    // Symbols::imageFingerprint() of the mapped image; 0 if unknown

  void **_imports[NUM_IMPORTS][NUM_IMPORT_TYPES];
  bool _imports_patchable;
  bool _debug_symbols;
  bool _vdso;

  FrameDesc *_dwarf_table;
  int _dwarf_table_length;
  const FrameDesc *_default_frame;

  int _capacity;
  int _count;
  CodeBlob *_blobs;

  // Running total of memoryUsage()'s formula, updated incrementally by the
  // same pre-publication mutators (constructor, add()/commitAdd(),
  // setDwarfTable()) instead of recomputed by iterating _blobs. Safe because
  // every contributing field is fixed before publication (see _published
  // below) -- there is no point after construction-and-population where this
  // total could be stale relative to a fresh recompute.
  long long _memory_usage;

  // Measured allocator overhead -- rounding to the size quantum plus the
  // per-chunk header -- on the name allocations counted in _memory_usage.
  // Tracked incrementally alongside it, by the same mutators, because overhead
  // is a function of *per-allocation* size and so cannot be recovered later
  // from a byte total: a 512 KB chunk pays ~0.003 %, a 96-byte node 16.7 %.
  //
  // The _blobs array is deliberately excluded. It is one allocation per
  // library, large enough that its overhead is a rounding error, and it comes
  // from new CodeBlob[] -- whose returned pointer is not guaranteed to be the
  // allocator's block base, so querying the allocator with it would be unsound.
  // Excluding it understates by a negligible amount rather than risking a wrong
  // reading.
  long long _name_overhead;

  // Set once the cache is registered into a CodeCacheArray (see markPublished()).
  // After that, memoryUsage() may be read lock-free from another thread (dump),
  // so the mutators that touch the fields it reads (add()/prepareAdd()/
  // commitAdd()/setDwarfTable()) must not run — asserted in debug. Standalone caches that
  // are never registered (e.g. JitCodeCache::_runtime_stubs, which is instead
  // guarded by its own JitCodeCache::_stubs_lock, with writers serialized by
  // JitCodeCache::_stubs_write_lock) stay unpublished, so the
  // asserts never fire for them. Atomic with release/acquire so the flag is
  // observably true on any thread that reaches a published cache — the store is
  // sequenced before CodeCacheArray::add()'s RELEASE publish of the pointer, and
  // the assert loads it with acquire — without a formal data race.
  std::atomic<bool> _published;

  void makeImportsPatchable();
  void saveImport(ImportId id, void** entry);
  void copyFrom(const CodeCache& other);

public:
  explicit CodeCache(const char *name, short lib_index = -1,
                     const void *min_address = NO_MIN_ADDRESS,
                     const void *max_address = NO_MAX_ADDRESS,
                     const char* image_base = NULL,
                     bool imports_patchable = false);
  // Copy constructor
  CodeCache(const CodeCache &other);
  // Not copy-assignable: nothing assigns a CodeCache, and a correct
  // operator= would have to release every blob name the target owns.
  CodeCache &operator=(const CodeCache &other) = delete;

  ~CodeCache();

  void dump();

  const char *name() const { return _name; }

  // Set once from the name, so stack walks need no per-frame string compare.
  bool isVdso() const { return _vdso; }

  const void *minAddress() const { return _min_address; }

  const void *maxAddress() const { return _max_address; }

  const char* imageBase() const { return _image_base; }

  bool contains(const void *address) const {
    return address >= _min_address && address < _max_address;
  }

  void setTextBase(const char *text_base) { _text_base = text_base; }

  void setPlt(unsigned int plt_offset, unsigned int plt_size) {
    _plt_offset = plt_offset;
    _plt_size = plt_size;
  }

  bool hasDebugSymbols() const { return _debug_symbols; }

  void setDebugSymbols(bool debug_symbols) { _debug_symbols = debug_symbols; }

  // Build-ID and remote symbolication support
  const char* buildId() const { return _build_id; }
  size_t buildIdLen() const { return _build_id_len; }
  bool hasBuildId() const { return _build_id != nullptr; }
  uintptr_t loadBias() const { return _load_bias; }
  short libIndex() const { return _lib_index; }

  // Sets the build-id (hex string) and stores the original byte length
  // build_id: null-terminated hex string (e.g., "abc123..." for 40-char string)
  // build_id_len: original byte length before hex conversion (e.g., 20 bytes)
  void setBuildId(const char* build_id, size_t build_id_len);
  void setLoadBias(uintptr_t load_bias) { _load_bias = load_bias; }

  // Identity of the file backing a mapping. dev is encoded as in
  // /proc/self/maps parsing: major << 8 | minor.
  static u64 makeFileId(unsigned long dev, unsigned long inode) {
    return u64(dev) << 32 | inode;
  }
  u64 fileId() const { return _file_id; }
  void setFileId(u64 file_id) { _file_id = file_id; }

  u64 imageFingerprint() const { return _image_fingerprint; }
  void setImageFingerprint(u64 fingerprint) { _image_fingerprint = fingerprint; }

  // Mark this cache as published into a CodeCacheArray. Call before the array
  // makes the pointer visible to readers; afterwards add()/prepareAdd()/
  // commitAdd()/setDwarfTable() must not be called (see _published).
  void markPublished() { _published.store(true, std::memory_order_release); }

  void add(const void *start, int length, const char *name,
           bool update_bounds = false);

  // Heap allocations that prepareAdd() makes for one later commitAdd().
  // commitAdd() takes ownership of name and grown and sets them to nullptr.
  // If no commitAdd() happens, the destructor frees them.
  struct PreparedAdd {
    char *name = nullptr;          // NativeFunc name copy, non-printables replaced
    long long name_size = 0;       // NativeFunc::allocSize() of the name
    long long name_overhead = 0;   // NativeFunc::nameOverhead() of the copy
    CodeBlob *grown = nullptr;     // filled copy of _blobs at twice the capacity, or
                                   // nullptr when the current array has a free slot
    int capacity = 0;              // _capacity that this preparation is valid for

    PreparedAdd() = default;
    ~PreparedAdd() {
      if (name != nullptr) {
        NativeFunc::destroy(name);
      }
      delete[] grown;
    }
    // Non-copyable: a copy would free the same allocations twice.
    PreparedAdd(const PreparedAdd &) = delete;
    PreparedAdd &operator=(const PreparedAdd &) = delete;
  };

  // Two-phase add() for a cache whose readers run in signal handlers under a
  // SpinLock (JitCodeCache::_runtime_stubs): prepareAdd() makes every heap
  // allocation and can run outside the lock; commitAdd() only stores and
  // copies pointers, so it is safe under the exclusive lock. commitAdd()
  // returns the replaced blob array (or nullptr), which the caller must
  // delete[] after it releases the lock. Between prepareAdd() and commitAdd()
  // nothing else may mutate this cache; the caller serializes the pair
  // against other writers. Pass a freshly constructed PreparedAdd.
  void prepareAdd(const char *name, PreparedAdd &prepared) const;
  CodeBlob *commitAdd(const void *start, int length, PreparedAdd &prepared,
                      bool update_bounds = false);
  void updateBounds(const void *start, const void *end);
  void sort();

  /**
   * Mark symbols matching the predicate with the given mark value,
   * returning how many symbols matched (callers may ignore it).
   *
   * This is called during profiler initialization to mark JVM internal functions
   * (MARK_VM_RUNTIME, MARK_INTERPRETER, MARK_COMPILER_ENTRY, MARK_JAVA_PROFILER).
   */
  template <typename NamePredicate>
  inline int mark(NamePredicate predicate, char value) {
      int marked = 0;
      for (int i = 0; i < _count; i++) {
          const char* blob_name = _blobs[i]._name;
          if (blob_name != NULL && predicate(blob_name)) {
              NativeFunc::set_mark(blob_name, value);
              marked++;
          }
      }

      if (value == MARK_VM_RUNTIME && _name != NULL) {
          // In case a library has no debug symbols
          NativeFunc::set_mark(_name, value);
      }
      return marked;
  }

  void addImport(void **entry, const char *name);
  void **findImport(ImportId id);
  // A symbol can have a second relocation slot (e.g. both a JUMP_SLOT and a
  // GLOB_DAT); patching must cover both, as patchImport() does.
  void **findImport(ImportId id, ImportType type);
  // Like findImport(), but never makes the GOT writable, so it does not touch
  // the library's memory. For bookkeeping only; patch through findImport().
  void **peekImport(ImportId id) const { return _imports[id][PRIMARY]; }
  // Read-only access to a single slot cell: returns the stored GOT-entry
  // pointer for the given import and slot, or NULL when nothing was saved
  // there. Never makes the GOT writable and never touches the library's
  // memory. Reads PRIMARY or SECONDARY; for bookkeeping only.
  void **peekImport(ImportId id, ImportType type) const { return _imports[id][type]; }
  // Makes the import slots writable even if they were made so before: when the
  // library was unloaded and reloaded at the same address, the new mapping's
  // GOT is read-only again under full RELRO.
  void makeImportsWritable() {
    makeImportsPatchable();
    _imports_patchable = true;
  }
  void patchImport(ImportId, void *hook_func);

#ifdef UNIT_TEST
  // Whether makeImportsWritable() has already switched this cache's import
  // slots to writable. Read-only observation for tests; compiled only into
  // gtest binaries.
  bool importsPatchableForTest() const { return _imports_patchable; }
#endif

  CodeBlob *findBlob(const char *name);
  CodeBlob *findBlobByAddress(const void *address);
  const void *binarySearch(const void *address, const char **name);
  const void *findSymbol(const char *name);
  const void *findSymbolByPrefix(const char *prefix);
  const void *findSymbolByPrefix(const char *prefix, int prefix_len);
  void findSymbolsByPrefix(std::vector<const char *> &prefixes,
                           std::vector<const void *> &symbols);

  void setDwarfTable(FrameDesc *table, int length, const FrameDesc &default_frame = FrameDesc::default_frame);
  FrameDesc findFrameDesc(const void *pc);

  // Live size of what this CodeCache owns on the heap: the blob array, the
  // per-symbol name strings (variable length), this cache's own name, and the
  // DWARF unwind table. An O(1) read of a running total (see _memory_usage).
  // The build-id string is deliberately excluded — it is mutated by the
  // background refresher and negligible in size (see the definition). Const and
  // lock-free: reads only fields that are stable once the library is published.
  long long memoryUsage() const;

  // Measured allocator overhead on the name allocations that memoryUsage()
  // counts (see _name_overhead). Same O(1) running-total read, same lock-free
  // guarantees.
  long long nameOverhead() const { return _name_overhead; }

  int count() { return _count; }
  CodeBlob* blob(int idx) {
    return &_blobs[idx];
  }
};

class CodeCacheArray {
private:
  CodeCache *_libs[MAX_NATIVE_LIBS];
  volatile int _reserved;       // next slot to reserve (CAS by writers)
  volatile int _count;          // published count (all indices < _count have non-NULL pointers)
  bool _overflow_reported;

public:
  CodeCacheArray() : _reserved(0), _count(0), _overflow_reported(false) {
    memset(_libs, 0, MAX_NATIVE_LIBS * sizeof(CodeCache *));
  }

  CodeCache *operator[](int index) const { return __atomic_load_n(&_libs[index], __ATOMIC_ACQUIRE); }

  // All indices < count() are guaranteed to have a non-NULL pointer.
  int count() const { return __atomic_load_n(&_count, __ATOMIC_ACQUIRE); }

  // Pointer-first add: reserve a slot via CAS on _reserved, store the
  // pointer with RELEASE, then advance _count. Readers see count() grow
  // only after the pointer is visible, so indices < count() never yield NULL.
  bool add(CodeCache *lib) {
    int slot = __atomic_load_n(&_reserved, __ATOMIC_RELAXED);
    do {
      if (slot >= MAX_NATIVE_LIBS) {
        Counters::increment(NATIVE_LIBS_DROPPED);
        if (!_overflow_reported) {
          _overflow_reported = true;
          LOG_WARN("Native library limit reached (%d). Additional libraries will not be tracked.", MAX_NATIVE_LIBS);
        }
        return false;
      }
    } while (!__atomic_compare_exchange_n(&_reserved, &slot, slot + 1,
                                          true, __ATOMIC_RELAXED, __ATOMIC_RELAXED));
    assert(__atomic_load_n(&_libs[slot], __ATOMIC_RELAXED) == nullptr);
    // Record this library's contribution to NM_NATIVE_SYMBOLS exactly once,
    // right here at publication -- not via a periodic recompute-and-overwrite
    // elsewhere. A cache that fails to publish (the overflow branch above) is
    // simply never recorded, so there is no corresponding decrement to get
    // right on the parse-failure/duplicate discard path in
    // Symbols::parseLibraries (which deletes an unpublished cache directly).
    // Because record() is a relaxed atomic add, concurrent publishers from
    // different threads (or a publish racing Profiler::dump()'s read of the
    // aggregate) can never clobber each other's contribution -- unlike the
    // read-modify-write a periodic setLive(sum-of-everything) would need.
    NativeMem::record(NM_NATIVE_SYMBOLS, lib->memoryUsage());
    // The allocator overhead on those same allocations, measured rather than
    // assumed, recorded at the same instant and by the same relaxed-atomic add
    // so it stays consistent with the logical bytes above.
    NativeMem::recordOverhead(NM_NATIVE_SYMBOLS, lib->nameOverhead());
    // Mark published before the RELEASE store makes the pointer visible, so any
    // later add()/prepareAdd()/commitAdd()/setDwarfTable() on this cache trips the assert (its
    // _blobs would then be read lock-free by memoryUsage() at dump time).
    lib->markPublished();
    // Store pointer before publishing count. The RELEASE here pairs with
    // the ACQUIRE load in operator[]/at() and count().
    __atomic_store_n(&_libs[slot], lib, __ATOMIC_RELEASE);
    // Advance _count to publish the new slot. Spin until our slot is next
    // in line, preserving contiguous ordering when multiple adds race.
    while (__atomic_load_n(&_count, __ATOMIC_RELAXED) != slot) {
      // wait for preceding slots to publish
    }
    __atomic_store_n(&_count, slot + 1, __ATOMIC_RELEASE);
    return true;
  }

  CodeCache* at(int index) const {
    if (index >= MAX_NATIVE_LIBS) {
      return nullptr;
    }
    return __atomic_load_n(&_libs[index], __ATOMIC_ACQUIRE);
  }

  // Sum the live memory of all registered libraries. Each lib->memoryUsage()
  // is now an O(1) read of a running total (see CodeCache::_memory_usage),
  // not a rescan of its symbol table, so this whole sum is O(libraries) --
  // still only called at dump time, but no longer the reason to avoid calling
  // it more often. The array is append-only, so iterating the published
  // prefix is safe alongside concurrent add()s.
  size_t memoryUsage() const {
    size_t total = 0;
    int n = count();
    for (int i = 0; i < n; i++) {
      CodeCache *lib = at(i);
      if (lib != nullptr) {
        total += (size_t)lib->memoryUsage();
      }
    }
    return total;
  }

#ifdef UNIT_TEST
  // Test teardown only: deletes every CodeCache and empties the array.
  // Must not race add(): a publisher would spin on _count after the reset
  // or store its pointer past the memset.
  void freeForTest() {
    for (int i = 0; i < count(); i++) {
      CodeCache *lib = at(i);
      if (lib != nullptr) {
        NativeMem::record(NM_NATIVE_SYMBOLS, -lib->memoryUsage());
        NativeMem::recordOverhead(NM_NATIVE_SYMBOLS, -lib->nameOverhead());
        delete lib;
      }
    }
    memset(_libs, 0, sizeof(_libs));
    _reserved = 0;
    _count = 0;
    _overflow_reported = false;
  }
#endif
};

#endif // _CODECACHE_H
