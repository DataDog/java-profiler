/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _FLIGHTRECORDER_H
#define _FLIGHTRECORDER_H

#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <limits.h>
#include <string.h>

#include "arch.h"
#include "taskBlockDiagnostics.h"
#include "arguments.h"
#include "buffers.h"
#include "common.h"
#include "countingAllocator.h"
#include "counters.h"
#include "nativeMem.h"
#include "dictionary.h"
#include "stringDictionary.h"
#include "event.h"
#include "frame.h"
#include "jfrMetadata.h"
#include "log.h"
#include "mallocArenaInputs.h"
#include "mallocArenaRule.h"
#include "mallocArenaWalker.h"
#include "mutex.h"
#include "objectSampler.h"
#include "recordingOutput.h"
#include "spinLock.h"
#include "threadFilter.h"
#include "threadIdTable.h"
#include "vmEntry.h"
#include "wallClockBlockTracker.h"

class VMSymbol;  // hotspot/vmStructs.h
class ProfiledThread;
struct CallTrace;

const u64 MAX_JLONG = 0x7fffffffffffffffULL;
const u64 MIN_JLONG = 0x8000000000000000ULL;
const int MAX_JFR_EVENT_SIZE = 256;
const int JFR_EVENT_FLUSH_THRESHOLD = RECORDING_BUFFER_LIMIT;
const int MAX_VAR64_LENGTH = 10;
const int MAX_VAR32_LENGTH = 5;

// Chain length Recording::recordReferenceChain() (flightRecorder.cpp) will
// actually serialize per datadog.ReferenceChain event, independent of
// the engine's own _hop_cap/frontier-table cap - the frontier table's
// defensive walk bound is its maxCapacity(), which can run into the tens of
// thousands of entries, and neither that cap nor _hop_cap is itself
// range-validated against a buffer-safe maximum (see arguments.cpp's own
// sub-option parsing). recordReferenceChain() truncates event->_hops to
// this many entries before writing, so its own worst-case size never
// depends on trusting either of those upstream caps to stay small - a chain
// longer than this is still truncated defense-in-depth even if a caller
// changes those caps later.
//
// Derived from the recording buffer's capacity, not a hand-picked constant:
// each serialized hop costs up to one chain entry (putVar32, <=
// MAX_VAR32_LENGTH) plus one edge label (putUtf8 = 1 encoding-tag byte + a
// var32 length prefix + MAX_REFERENCE_CHAIN_EDGE_LABEL payload bytes), and
// the event's fixed fields cost REFERENCE_CHAIN_EVENT_FIXED_BYTES - so a
// full-cap event always fits inside RECORDING_BUFFER_LIMIT and the
// reservation in recordReferenceChain() can never underflow (a fixed 4096
// allowed a ~438 KB worst case against a 61 KB buffer - a debug assert and
// a release-mode write past the buffer).
const int REFERENCE_CHAIN_EVENT_FIXED_BYTES =
    MAX_VAR32_LENGTH /* multi-byte event size prefix */ +
    4 * MAX_VAR64_LENGTH /* type id, start_time, target_tag,
                            leak_tag_incarnation */ +
    3 * MAX_VAR32_LENGTH /* depth, totalHops, chain count */ +
    32 /* rootKind string, generous */ +
    MAX_VAR32_LENGTH /* edges count */;
const int REFERENCE_CHAIN_EVENT_PER_HOP_BYTES =
    MAX_VAR32_LENGTH /* chain entry */ +
    1 + MAX_VAR32_LENGTH + MAX_REFERENCE_CHAIN_EDGE_LABEL /* edge label */;
const int MAX_REFERENCE_CHAIN_EVENT_HOPS =
    (RECORDING_BUFFER_LIMIT - REFERENCE_CHAIN_EVENT_FIXED_BYTES) /
    REFERENCE_CHAIN_EVENT_PER_HOP_BYTES;

#ifndef CONCURRENCY_LEVEL
const int CONCURRENCY_LEVEL = 16;
#endif
const u16 ACC_SYNTHETIC = 0x1000;
const u16 ACC_BRIDGE = 0x0040;
const u16 ACC_HIDDEN = ACC_SYNTHETIC | ACC_BRIDGE;

class Profiler;
class Lookup;

struct CpuTime {
  u64 real;
  u64 user;
  u64 system;
};

struct CpuTimes {
  CpuTime proc;
  CpuTime total;
};

class SharedLineNumberTable {
public:
  int _size;
  // Either the buffer jvmti->GetLineNumberTable() returned, held directly (not
  // a copy) and freed via jvmti->Deallocate() (see ~SharedLineNumberTable())
  // so native-memory-tracking accounting stays correct, or -- when
  // _jvmti_allocated is false -- a malloc'd table decoded from VM metadata by
  // HotspotSupport::resolve(), freed via free(). Either way the array is
  // decoupled from the Method's lifetime, so holding onto it is safe across
  // class unload.
  jvmtiLineNumberEntry* _table;
  bool _jvmti_allocated;

  SharedLineNumberTable(int size, jvmtiLineNumberEntry *ptr, bool jvmti_allocated = true) :
    _size(size), _table(ptr), _jvmti_allocated(jvmti_allocated) {}
  ~SharedLineNumberTable();
  // The destructor frees _table, so a copy would free it twice.
  SharedLineNumberTable(const SharedLineNumberTable&) = delete;
  SharedLineNumberTable& operator=(const SharedLineNumberTable&) = delete;
  SharedLineNumberTable(SharedLineNumberTable&&) = delete;
  SharedLineNumberTable& operator=(SharedLineNumberTable&&) = delete;
};

class MethodInfo {
public:
  MethodInfo()
      : _mark(false), _is_entry(false), _referenced(false), _unloaded(false),
        _hidden(false), _age(0), _key(0), _class(0), _name(0), _sig(0),
        _modifiers(0), _line_number_table(nullptr), _type() {}

  bool _mark;
  bool _is_entry;
  bool _referenced;  // Tracked during writeStackTraces() for cleanup
  bool _unloaded;    // Last fill wrote the "<unloaded>" sentinel
  bool _hidden;      // Declaring class is a hidden/anonymous class
  int _age;          // Consecutive chunks without reference (0 = recently used)
  u32 _key;
  u32 _class;
  u32 _name;
  u32 _sig;
  jint _modifiers;
  std::shared_ptr<SharedLineNumberTable> _line_number_table;
  FrameTypeId _type;

  inline jint getLineNumber(jint bci);
  inline bool isHidden();
};

// MethodMap's key can be derived from 4 sources:
// 1) jmethodID for Java methods
// 2) raw Method* and its frame tag, for HotSpot frames without a jmethodID
// 3) void* address for native method names
// 4) Encoded RemoteFrameInfo
// The values of the keys are potentially overlapping, so we use 
// the highest 2 bits to distinguish them.
// Key encoding (top two bits):
//   00 - jmethodID, or with bit 61 set a raw Method* (see makeRawKey())
//   10 - void* address (native frame names)
//   01 - RemoteFrameInfo (packed remote symbolication)
//   11 - vtable_receiver class_id (BCI_VTABLE_RECEIVER* frames)
class MethodMap
    : public std::map<unsigned long, MethodInfo, std::less<unsigned long>,
                       CountingAllocator<std::pair<const unsigned long, MethodInfo>,
                                          NM_METHOD_MAP>> {
public:
  static constexpr unsigned long ADDRESS_MARK = 0x8000000000000000ULL;
  static constexpr unsigned long REMOTE_FRAME_MARK = 0x4000000000000000ULL;
  static constexpr unsigned long VTABLE_RECEIVER_MARK = ADDRESS_MARK | REMOTE_FRAME_MARK;
  static constexpr unsigned long KEY_TYPE_MASK = ADDRESS_MARK | REMOTE_FRAME_MARK;
  static constexpr unsigned long RAW_METHOD_MARK = 0x2000000000000000ULL;
  static constexpr int RAW_METHOD_TAG_SHIFT = 48;
  static constexpr uint32_t RAW_METHOD_TAG_MASK = 0x1fff;

  MethodMap() {}

  static unsigned long makeKey(jmethodID method) {
    unsigned long key = (unsigned long)method;
    assert((key & KEY_TYPE_MASK) == 0);
    return key;
  }

  static unsigned long makeKey(const char* addr) {
    unsigned long key = (unsigned long)addr;
    assert((key & KEY_TYPE_MASK) == 0);
    return (key | ADDRESS_MARK);
  }

  static unsigned long makeKey(unsigned long packed_remote_frame) {
    unsigned long key = packed_remote_frame;
    assert((key & KEY_TYPE_MASK) == 0);
    return (key | REMOTE_FRAME_MARK);}

  // A raw frame's row: its untagged Method* (below 2^48, which
  // HotspotSupport::fillJavaFrame() checks when it stores the frame), the low 13 bits of its tag, and
  // RAW_METHOD_MARK, which keeps it apart from every jmethodID. The truncated
  // tag only has to separate loads of a class at the same address that are
  // both accepted in one dump; Lookup::fillRawMethod() keeps refused frames
  // away from the rows, and refills every row at its first use in a chunk.
  static unsigned long makeRawKey(const void* untagged_method, uint32_t tag) {
    unsigned long key = (unsigned long)untagged_method;
    assert((key >> RAW_METHOD_TAG_SHIFT) == 0);
    return key | RAW_METHOD_MARK |
           ((unsigned long)(tag & RAW_METHOD_TAG_MASK) << RAW_METHOD_TAG_SHIFT);
  }

  // BCI_VTABLE_RECEIVER* frames key by the resolved class_id (not by the
  // VMSymbol* captured at sample time), so two distinct Symbol addresses
  // for the same class name collapse to a single MethodInfo row — except for
  // the hidden bit: a hidden and an ordinary receiver sharing one class entry
  // (the unresolved sentinel, or a class id reached under both verdicts) must
  // not share a Method.hidden verdict, so the bit splits them into two rows.
  // Bit 32 is free: the mark occupies bits 63-62 and class_id fits in 32 bits.
  static constexpr unsigned long VTABLE_RECEIVER_HIDDEN_BIT = 0x100000000ULL;
  static unsigned long makeVTableReceiverKey(u32 class_id, bool hidden) {
    unsigned long key = (unsigned long)class_id;
    assert((key & KEY_TYPE_MASK) == 0);
    return (key | VTABLE_RECEIVER_MARK |
            (hidden ? VTABLE_RECEIVER_HIDDEN_BIT : 0));
  }

  // JFR method-pool id allocator. Ids must be unique among the methods written
  // in a single chunk, but may be recycled once a method is erased by
  // cleanupUnreferencedMethods() — an erased method is never written again, so
  // its id is free for reuse. Recycling freed ids bounds the id range to the
  // peak number of live methods (keeping LEB128 encoding compact) while
  // guaranteeing no two live methods ever share an id. Id 0 stays reserved as
  // the "no entry" sentinel. Single-threaded: only touched on the dump thread
  // (allocId from resolveMethod under lockAll, freeId from
  // cleanupUnreferencedMethods under the recording lock).
  u32 allocId() {
    if (!_free_ids.empty()) {
      u32 id = _free_ids.back();
      _free_ids.pop_back();
      return id;
    }
    return ++_id_high_water;
  }

  void freeId(u32 id) {
    if (id != 0) {
      _free_ids.push_back(id);
    }
  }

  // Pool id for Lookup::_unknown_method, the shared row for frames that could
  // not be resolved. That row deliberately lives outside this map (see
  // Lookup::unknownMethod()), so it needs an id that no map entry can ever be
  // given: drawn from the same counter so it cannot collide, but drawn only
  // once for the life of the recording and never recycled, since
  // cleanupUnreferencedMethods() only ever erases -- and frees the ids of --
  // actual map entries.
  u32 unknownMethodId() {
    if (_unknown_method_id == 0) {
      _unknown_method_id = allocId();
    }
    return _unknown_method_id;
}

private:
  u32 _id_high_water = 0;
  u32 _unknown_method_id = 0;
  std::vector<u32> _free_ids;
};

// Overrides of the name-based hidden-class verdict for java.lang.Class.hidden,
// keyed by _class_map id. The table is recording-scoped, dump-thread only,
// sparse, and needs no concurrency, so a sorted contiguous vector of
// (class id, hidden) pairs replaces a node-per-entry map whose small heap
// nodes feed malloc-arena fragmentation.
class ClassHiddenOverrides {
public:
  ClassHiddenOverrides() = default;
  ClassHiddenOverrides(const ClassHiddenOverrides &) = delete;
  ClassHiddenOverrides &operator=(const ClassHiddenOverrides &) = delete;

  // Inserts or updates `class_id`'s override. Dump-thread only.
  void set(u32 class_id, bool hidden) {
    auto it = lowerBound(class_id);
    if (it != _entries.end() && it->first == class_id) {
      it->second = hidden;
    } else {
      _entries.insert(it, std::make_pair(class_id, hidden));
    }
  }

  // Removes `class_id`'s override if present. Dump-thread only.
  void erase(u32 class_id) {
    auto it = lowerBound(class_id);
    if (it != _entries.end() && it->first == class_id) {
      _entries.erase(it);
    }
  }

  // Binary search for `class_id`'s override. Returns false on a miss (and
  // leaves `*hidden` untouched); on a hit writes the value and returns true.
  bool find(u32 class_id, bool *hidden) const {
    auto it = lowerBound(class_id);
    if (it == _entries.end() || it->first != class_id) {
      return false;
    }
    *hidden = it->second;
    return true;
  }

  bool empty() const { return _entries.empty(); }

  size_t size() const { return _entries.size(); }

private:
  using Entry = std::pair<u32, bool>;

  std::vector<Entry, CountingAllocator<Entry, NM_JFR_BUFFERS>>::const_iterator
  lowerBound(u32 class_id) const {
    return std::lower_bound(
        _entries.begin(), _entries.end(), class_id,
        [](const Entry &entry, u32 id) { return entry.first < id; });
  }

  std::vector<Entry, CountingAllocator<Entry, NM_JFR_BUFFERS>>::iterator
  lowerBound(u32 class_id) {
    return std::lower_bound(
        _entries.begin(), _entries.end(), class_id,
        [](const Entry &entry, u32 id) { return entry.first < id; });
  }

  // Sorted by class id ascending; CountingAllocator keeps the NM_JFR_BUFFERS
  // accounting the node-based map had.
  std::vector<Entry, CountingAllocator<Entry, NM_JFR_BUFFERS>> _entries;
};

class Recording {
  friend class FlightRecorder;
  friend ObjectSampler;
  friend Profiler;
  friend Lookup;
  // Gtest access to private serializer invariants; the production constructor
  // requires a live JVMTI environment.
  friend class RecordingTestAccessor;

private:
  static char *_agent_properties;
  static char *_jvm_args;
  static char *_jvm_flags;
  static char *_java_command;

  // Determines how many of `children` writeElement() will actually serialize
  // at the given depth, applying the same null-child and depth-limit skip
  // rules the recursive writer uses. Both the child_count written to the
  // buffer and the recursion in writeElement() call this single function, so
  // the encoded count can never diverge from what actually gets serialized.
  static size_t countSerializableChildren(
      const std::vector<const Element *> &children, int depth);
#ifdef DEBUG
  static void writeUnwindFailureEvent(Buffer *buf, u64 ticks, const char *kind,
                                     const char *name, u64 count);
#endif

  // A zero event->_sample_ticks timestamps the sample with the current TSC.
  static void writeSampleHeader(Buffer *buf, u64 type, int tid, u64 call_trace_id,
                                u64 correlation_id, ExecutionEvent *event);

  // Encodes the stack-pool record header. A Java entry root can establish
  // completeness only when the walker has not already reported missing frames.
  static void writeStackTraceHeader(Buffer *buf, const CallTrace *trace,
                                   const MethodInfo *root);
  // Writes one stack-pool record and counts each unresolved frame once: the
  // root is resolved again for the header but counted only in the frame loop.
  // flush(flush_ctx, buf) runs after every frame, as the buffer can fill mid-trace.
  using FlushFn = void (*)(void *flush_ctx, Buffer *buf);
  static void writeStackTrace(Buffer *buf, CallTrace *trace, Lookup *lookup,
                              FlushFn flush, void *flush_ctx);

  RecordingBuffer _buf[CONCURRENCY_LEVEL];
  // we have several tables to avoid lock contention
  // we have a second dimension to allow a switch in the active table
  ThreadIdTable _thread_ids[CONCURRENCY_LEVEL][2];
  std::atomic<int> _active_index{0};  // 0 or 1 globally
  std::atomic<u32> _thread_table_overflow{0};
  // Stop archives full tables before reusing their slots; writeThreads unions the saved IDs.
  std::vector<int, CountingAllocator<int, NM_JFR_BUFFERS>> _archived_thread_ids;
  using VirtualThreadName =
      std::basic_string<char, std::char_traits<char>, CountingAllocator<char, NM_JFR_BUFFERS>>;
  using VirtualThreadMap = std::unordered_map<
      u64, VirtualThreadName, std::hash<u64>, std::equal_to<u64>,
      CountingAllocator<std::pair<const u64, VirtualThreadName>, NM_JFR_BUFFERS>>;
  // Java thread id -> name, sharded by virtualThreadShard(id) so an id has one entry per chunk.
  // Writers hold the shard lock and a shared _rec_lock; writeThreads() drains under the
  // exclusive _rec_lock, so no double buffer is needed.
  VirtualThreadMap _virtual_threads[CONCURRENCY_LEVEL];
  SpinLock _virtual_thread_locks[CONCURRENCY_LEVEL];
  std::atomic<u32> _virtual_thread_count{0};
  // writeThreads() frees a drained shard's bucket array above this size (8 KiB on 64-bit).
  static constexpr size_t VIRTUAL_THREAD_KEPT_BUCKETS = 1024;
  static int virtualThreadShard(u64 java_thread_id);

  int _fd;
  RecordingOutput _output;
  // Cold sequences (constructor, chunk finish, chunk restart) write only to
  // _buf[0]. After their first failed flush, _buf[0] serves as scratch and is
  // left empty when ColdIoScope ends.
  bool _cold_io = true;
  bool _cold_failed = false;
  class ColdIoScope {
    Recording& _rec;
  public:
    explicit ColdIoScope(Recording& rec) : _rec(rec) { _rec._cold_io = true; }
    ~ColdIoScope() { _rec.endColdIo(); }
    ColdIoScope(const ColdIoScope&) = delete;
    ColdIoScope& operator=(const ColdIoScope&) = delete;
  };
  void holdColdFailure();
  void endColdIo();
  bool _chunk_open = true;
  u64 _chunk_sequence = 1;
  u64 _first_retained_chunk = 1;
  // Returns -1 on output failure, before the next step that changes shared state.
  off_t finishChunkContents(bool end_recording, bool do_cleanup);
  bool patch(Buffer* buf, size_t size, off_t offset);
  RecordingOutput::Delivery closeOutput();
  off_t _chunk_start;
  MethodMap _method_map;
  // The sampling-epoch mutex serializes access; shared _rec_lock pins the Recording.
  // Signals never access this map.
  // Pruning keeps only closed epochs still referenced by retained wall segments.
  std::map<u64, WallClockEpochEvent, std::less<u64>,
           CountingAllocator<std::pair<const u64, WallClockEpochEvent>, NM_WALLCLOCK>> _wall_epochs;
  // About 100 bytes per entry; this floor keeps the unpruned map near 400 KiB.
  static constexpr size_t kMinWallEpochPruneThreshold = 4096;
  // At least as many inserts as retained entries separate two close-time prunes.
  size_t _wall_epoch_prune_threshold = kMinWallEpochPruneThreshold;
  // Recording-scoped VMStructs overrides for java.lang.Class.hidden, keyed by
  // _class_map id. Populated only when an authoritative VMStructs verdict
  // disagrees with JVMSupport::isHiddenClassName(); dump-thread only. A sorted
  // vector, so an override costs no per-entry allocation.
  ClassHiddenOverrides _class_hidden;

  Arguments _args;

  // Malloc arena detector state. It lives as long as the Recording, so it
  // survives switchChunk() and is dropped with the Recording on stop.
  MallocArenaInputs _arena_inputs;
  MallocArenaWarningState _arena_warning;
  // Set by switchChunk(); the next writeMallocArenaEvents() call re-emits the
  // active warning state, so that every chunk file carries it.
  bool _arena_reemit;
  // mallinfo2().fordblks of the last updateMallocArenaStats() call. Valid only
  // when _has_malloc_free_held is true.
  bool _has_malloc_free_held;
  u64 _malloc_free_held;

  u64 _start_time;
  u64 _recording_start_time;
  u64 _start_ticks;
  u64 _recording_start_ticks;
  u64 _stop_time;
  u64 _stop_ticks;

  u64 _bytes_written;

  int _tid;
  int _available_processors;
  int _recorded_lib_count;

  bool _cpu_monitor_enabled;
  Buffer _cpu_monitor_buf;
  CpuTimes _last_times;

  // Per-category NativeMem state captured immediately AFTER writeCpool(), and
  // emitted by the following chunk.
  //
  // The chunk's own counters are necessarily sampled before serialization: the
  // chunk header records cpool_offset as the boundary between the event section
  // and the constant pool, so no event may be appended once writeCpool() has
  // run. But writeCpool() is where the method map is built and the dictionary
  // grows -- by two orders of magnitude in a large recording -- so a consumer
  // reading only the in-chunk values never sees the cost of serialization.
  //
  // The post-flush live values are the genuinely new signal here. The
  // post-flush max is NativeMem::max(cat), a lifetime monotonic high-water
  // mark that nothing resets in production, so it carries the same
  // cross-flush attribution ambiguity as native_mem_max_bytes -- a per-flush
  // peak can only be recovered by a consumer differencing
  // post_flush_max[N] against the in-chunk native_mem_max_bytes emitted in
  // chunk N.
  bool _has_post_flush;
  long long _post_flush_live[NM_NUM_CATEGORIES];
  long long _post_flush_max[NM_NUM_CATEGORIES];
  void capturePostFlushNativeMem();

  static float ratio(float value) {
    return value < 0 ? 0 : value > 1 ? 1 : value;
  }

public:
  Recording(int fd, Arguments &args);
#ifdef UNIT_TEST
  // Buffer/table-only serializer fixture; the caller owns its real output fd.
  explicit Recording(int fd) : _fd(-1), _output(fd), _bytes_written(0) {}
#endif
  ~Recording();

  bool copyTo(int target_fd);
  off_t finishChunk();

  off_t finishChunk(bool end_recording, bool do_cleanup = false);
  // Consumes fd, retaining sealed source chunks on failed delivery.
  RecordingOutput::Delivery switchChunk(int fd);
#ifdef UNIT_TEST
  enum class ContinuationStage { BEFORE_RESTART, AFTER_RESTART };
  static void (*continuationHookForTest)(ContinuationStage stage);
#endif
  bool outputGood() const { return _output.good(); }
  bool prepareDumpTarget(int fd) const { return _output.prepareTarget(fd); }
  // Caller holds _rec_lock exclusively, or shared plus the sampling-epoch mutex;
  // pending is sorted and covers every segment that can still reference a closed epoch.
  void pruneWallEpochs(const WallClockBlockTracker::EpochStarts& pending);

  void cpuMonitorCycle();
  void appendRecording(const char *target_file, size_t size);

  RecordingBuffer *buffer(int lock_index);

  bool parseAgentProperties();

  bool flush(Buffer *buf);
  bool flushIfNeeded(Buffer *buf, int limit = JFR_EVENT_FLUSH_THRESHOLD);
  void writeHeader(Buffer *buf);

  void writeMetadata(Buffer *buf);

  void writeElement(Buffer *buf, const Element *e, int depth = 0);

  void writeEventSizePrefix(Buffer *buf, int start);

  void writeRecordingInfo(Buffer *buf);

  void writeSettings(Buffer *buf, Arguments &args);

  void writeStringSetting(Buffer *buf, int category, const char *key,
                          const char *value);

  void writeBoolSetting(Buffer *buf, int category, const char *key, bool value);

  void writeIntSetting(Buffer *buf, int category, const char *key,
                       long long value);
  void writeListSetting(Buffer *buf, int category, const char *key,
                        const char *base, int offset);

  void writeDatadogSetting(Buffer *buf, int length, const char *name,
                           const char *value, const char *unit);

  void writeDatadogProfilerConfig(Buffer *buf, long cpuInterval,
                                  long wallInterval, long allocInterval,
                                  long memleakInterval, long memleakCapacity,
                                  double memleakRatio, bool gcGenerations,
                                  int modeMask, const char *cpuEngine);

  void writeHeapUsage(Buffer *buf, long value, bool live);
  void writeOsCpuInfo(Buffer *buf);
  void writeJvmInfo(Buffer *buf);
  void writeSystemProperties(Buffer *buf);
  void writeNativeLibraries(Buffer *buf);
  // Writes the cpool checkpoint. Returns the number of pool sections actually
  // emitted (empty variable pools are skipped) and reports the byte offset of
  // the pool-count placeholder within the cpool via *count_offset_in_cpool, so
  // the caller can back-patch it flush-safe alongside the cpool size field.
  int writeCpool(Buffer *buf, int *count_offset_in_cpool);

  void writeFrameTypes(Buffer *buf);

  void writeThreadStates(Buffer *buf);

  void writeExecutionModes(Buffer *buf);
  // writeThreads always emits: _tid is inserted unconditionally so the thread
  // pool is never empty. The following variable-pool writers return 1 if a
  // section was emitted, 0 if the pool was empty and skipped.
  void writeThreads(Buffer *buf);

  int writeStackTraces(Buffer *buf, Lookup *lookup);

  int writeMethods(Buffer *buf, Lookup *lookup);

  int writeClasses(Buffer *buf, Lookup *lookup);

  int writePackages(Buffer *buf, Lookup *lookup);

  int writeConstantPoolSection(Buffer *buf, JfrType type,
                               std::map<u32, const char *> &constants);

  int writeConstantPoolSection(Buffer *buf, JfrType type,
                               Dictionary *dictionary);
  int writeConstantPoolSection(Buffer *buf, JfrType type,
                               StringDictionaryBuffer *buffer);

  void writeLogLevels(Buffer *buf);

  void writeCounters(Buffer *buf);

  void updateNativeMemStats();
  // True unless a replacement allocator (tcmalloc/jemalloc) has been
  // LD_PRELOAD'd over glibc's malloc/free, or this is an ASan/TSan build
  // (whose runtime allocator replaces glibc's). __GLIBC__ alone cannot tell: it
  // reflects the headers the binary was compiled against, not which
  // allocator is actually serving malloc()/free() at runtime. See
  // updateMallocArenaStats() for why this matters. Exposed for
  // RecordingTestAccessor.
  static bool glibcMallocActive();
  // Walk gate. Precedence: no SIGSEGV recovery (UNSUPPORTED_JVM), replacement
  // allocator (REPLACED_ALLOCATOR), hugetlb heaps (HUGETLB_TUNABLE).
  // Exposed for RecordingTestAccessor.
  static ArenaWalkStatus gateStatus(bool fault_recovery, bool glibc_active,
                                    bool hugetlb);
  // Process-wide malloc arena state (glibc mallinfo2, resolved at runtime --
  // see mallocInfo.h). Flush path only -- takes every arena lock, so not
  // async-signal-safe. No-op when the runtime allocator does not provide
  // mallinfo2() (glibc < 2.33, musl, macOS), and also when
  // glibcMallocActive() reports a replacement allocator.
  void updateMallocArenaStats();
  void writeNativeMem(Buffer *buf);
  // Writes one datadog.MallocArenaStats event, and a datadog.MallocArenaWarning
  // event on a state change, and again on the first chunk after switchChunk()
  // while a warning is active. Flush path only. Does nothing off Linux glibc.
  void writeMallocArenaEvents(Buffer *buf);

  void writeUnwindFailures(Buffer *buf);

  void writeContextSnapshot(Buffer *buf, const Context &context);
  void writeCurrentContext(Buffer *buf);

  void recordExecutionSample(Buffer *buf, int tid, u64 call_trace_id,
                             u64 correlation_id, ExecutionEvent *event);
  void recordMethodSample(Buffer *buf, int tid, u64 call_trace_id,
                          u64 correlation_id, ExecutionEvent *event,
                          const Context *context = nullptr);
  void recordWallClockEpoch(Buffer *buf, WallClockEpochEvent *event);
  bool wallEpochPruneDue() const {
    return _wall_epochs.size() >= _wall_epoch_prune_threshold;
  }
  void recordTraceRoot(Buffer *buf, int tid, TraceRootEvent *event);
  void recordQueueTime(Buffer *buf, int tid, QueueTimeEvent *event);
  void recordTaskBlock(Buffer *buf, u64 thread_key, TaskBlockEvent *event);
  void recordAllocation(RecordingBuffer *buf, int tid, u64 call_trace_id,
                        AllocEvent *event);
  void recordMallocSample(Buffer *buf, int tid, u64 call_trace_id,
                          MallocEvent *event);
  void recordNativeSocketSample(Buffer *buf, int tid, u64 call_trace_id,
                                NativeSocketEvent *event);
  void recordHeapLiveObject(Buffer *buf, int tid, u64 call_trace_id,
                            ObjectLivenessEvent *event);
  void recordReferenceChain(Buffer *buf, ReferenceChainEvent *event);
  void recordReferenceChainAbandoned(Buffer *buf,
                                     ReferenceChainAbandonedEvent *event);
  void recordMonitorBlocked(Buffer *buf, int tid, u64 call_trace_id,
                            LockEvent *event);
  void recordThreadPark(Buffer *buf, int tid, u64 call_trace_id,
                        LockEvent *event);
  void recordCpuLoad(Buffer *buf, float proc_user, float proc_system,
                     float machine_total);

  bool addThread(int lock_index, int tid);
  // Thread-pool key of a virtual thread. Valid ids are in [1, MAX_VIRTUAL_THREAD_ID), so a key
  // never equals an int tid, positive or sign-extended negative.
  static constexpr u64 VIRTUAL_THREAD_KEY_BASE = 1ULL << 32;
  static constexpr u64 MAX_VIRTUAL_THREAD_ID = 1ULL << 62;
  // Exact bound on the distinct virtual threads admitted per chunk.
  static constexpr u32 VIRTUAL_THREAD_POOL_CAPACITY = 16384;
  static u64 virtualThreadKey(u64 java_thread_id) {
    return VIRTUAL_THREAD_KEY_BASE + java_thread_id;
  }
  // Caller holds a shared _rec_lock; not signal-safe (blocks on a shard lock and allocates).
  // False for an invalid id, or for a new id once the chunk holds VIRTUAL_THREAD_POOL_CAPACITY.
  bool addVirtualThread(const VirtualThreadIdentity &identity);
  // Normal thread, exclusive recording lock: preserve old event references before clearing capacity.
  bool recoverThreadTableCapacity();

private:
  void cleanupUnreferencedMethods();
};

class ResolveMethodState;
class ResolvedMethod;
class Lookup {
public:
  Recording *_rec;
  MethodMap *_method_map;
  StringDictionary *_classes;
  ClassHiddenOverrides *_class_hidden;
  // Per-dump VMSymbol* -> resolved class_id cache for BCI_VTABLE_RECEIVER*
  // frames. Two purposes: (1) amortise the SafeAccess work to once per
  // distinct Symbol pointer per dump; (2) the resolved class_id is used
  // as the MethodMap key, so distinct Symbol* addresses for the same
  // class name (class unload/reload mid-chunk) collapse to a single
  // MethodInfo row. `hidden` is the name heuristic on the final stored
  // class name and feeds Method.hidden for the unknown tri-state; the
  // authoritative states come from the frame's bci instead. The cached
  // class id depends on the frame's tri-state bci (hidden-name
  // normalization), so the same Symbol sampled under different flag
  // readability (unknown first, hidden later) collapses to whichever
  // resolved first; the MethodMap key still splits the rows by verdict.
  struct VTableReceiverEntry {
    u32 class_id;
    bool hidden;
    // False for the failed-resolve sentinel row: overrides must never be
    // recorded against that shared class id.
    bool resolved;
    // Last authoritative verdict for this Symbol, BCI_VTABLE_RECEIVER when
    // only the unknown state was seen so far. Later unknown frames use it
    // instead of the name heuristic.
    jint verdict;
    // The verdict whose normalization the stored class_id reflects; a cache
    // hit with a different authoritative verdict re-resolves (retrying after
    // a failed refresh), an identical one reuses the id unchanged.
    jint canonical_for_verdict;
  };
  std::unordered_map<void*, VTableReceiverEntry, std::hash<void*>, std::equal_to<void*>,
                      CountingAllocator<std::pair<void* const, VTableReceiverEntry>, NM_JFR_BUFFERS>>
      _vtable_receiver_cache;

  // Per-dump cache of raw Method* frame resolutions (HotSpot cstack=vm frames
  // whose class had no jmethodID when sampled): the filled row, or nullptr if
  // the frame was refused. The same raw method recurs in many traces, and
  // each resolution sets up crash protection, checks the class against the
  // dump's pinned classes and its redefinition mark, and reads names and line
  // numbers. Keyed by the
  // untagged Method* and the frame's full tag, so occurrences that differ
  // only in bci or frame type share one entry. A cached result stays right
  // for the whole dump: an accepted frame was sampled from that method, and a
  // refused one stays refused. Recording::writeCpool() constructs a Lookup
  // for each dump, so the cache never outlives one. MethodMap nodes are not
  // erased while a Lookup exists, so the row pointers stay valid.
  struct RawMethodKey {
    const void* method;
    uint32_t tag;
    bool operator==(const RawMethodKey& o) const { return method == o.method && tag == o.tag; }
  };
  struct RawMethodKeyHash {
    size_t operator()(const RawMethodKey& k) const {
      return std::hash<const void*>()(k.method) ^ ((size_t)k.tag * KNUTH_MULTIPLICATIVE_CONSTANT);
    }
  };
  std::unordered_map<RawMethodKey, MethodInfo*, RawMethodKeyHash, std::equal_to<RawMethodKey>,
                     CountingAllocator<std::pair<const RawMethodKey, MethodInfo*>, NM_JFR_BUFFERS>>
      _raw_method_cache;

  Dictionary _packages;
  SymbolDictionary _symbols;

  // The single row every frame that could not be resolved collapses onto.
  //
  // Deliberately NOT a MethodMap entry: resolveMethod()'s siglongjmp landing pad
  // hands this row back with crash protection already disarmed, so it must be
  // reachable without touching the map, whose operator[] allocates a node.
  //
  // Because it is outside the map, the map walk in writeMethods() cannot see it,
  // so writeMethods() emits it separately. It has to reach the method pool:
  // writeStackTraces() writes its _key for every frame that resolved to it, and
  // a _key with no matching pool entry is a dangling reference in the chunk.
  // Public for that reason, matching _method_map/_symbols above.
  MethodInfo _unknown_method;

  // Grants gtest access to the private recordClassHidden() guards, same
  // pattern as RecordingTestAccessor.
  friend class LookupClassHiddenAccessor;

private:
  void fillNativeMethodInfo(MethodInfo *mi, const char *name,
                            const char *lib_name, ResolveMethodState& state);
  void fillRemoteFrameInfo(MethodInfo *mi, const RemoteFrameInfo *rfi);
  void cutArguments(char *func);
  // Returns false without writing any of mi's fields when there was nothing
  // to fill (JNI PushLocalFrame failed, or the JVM isn't in JVMTI_PHASE_START/
  // JVMTI_PHASE_LIVE) -- callers must not mark/allocate a key for mi in that
  // case. Every other path (including the "<unloaded>" stale-jmethodID
  // sentinel) fully populates mi and returns true.
  bool fillJavaMethodInfo(MethodInfo *mi, jmethodID method, bool first_time, ResolveMethodState& state);
  // Fills mi from a raw Method* already resolved by HotspotSupport::resolve(),
  // taking ownership of its line number table. No JNI/JVMTI.
  void fillJavaMethodInfo(MethodInfo *mi, ResolvedMethod& resolved);
  // Sets mi's class/name/signature ids with synthetic-accessor/LambdaForm
  // normalisation and records any authoritative hidden-class override.
  // class_name is an internal name, not necessarily NUL-terminated at class_name_len.
  void fillJavaMethodNames(MethodInfo *mi, const char *class_name, size_t class_name_len,
                           const char *method_name, const char *method_sig,
                           bool hidden, bool authoritative);
  void recordClassHidden(u32 class_id, const char *stored_name, size_t stored_name_len,
                         bool hidden, bool authoritative);
  // The verdict vs the name-heuristic form, for callers holding the hidden
  // state but not the stored name (vtable receivers).
  void recordClassHidden(u32 class_id, bool hidden, bool name_hidden);
  bool has_prefix(const char *str, const char *prefix) const {
    return strncmp(str, prefix, strlen(prefix)) == 0;
  }
  // Length-bounded variant for buffers that may not be NUL-terminated.
  bool has_prefix_n(const char *buf, size_t buf_len, const char *prefix) const {
    size_t plen = strlen(prefix);
    return buf_len >= plen && strncmp(buf, prefix, plen) == 0;
  }

  // Resolves a VMSymbol* captured at sample time (BCI_VTABLE_RECEIVER*) into a
  // class id in _classes, applying the synthetic-accessor/LambdaForm
  // normalisation inline. Crash-safe under concurrent class unloading: all
  // reads of the Symbol go through SafeAccess (safefetch + bounded copy), so
  // a Symbol freed and its page unmapped between sample and dump cannot
  // SIGSEGV the dump thread. `normalize_hidden` renames "+0x<hex>" to
  // ".0x<hex>" and is the caller's hidden verdict: true for the
  // authoritative hidden state and for unknown receivers on JDK 24+ (name
  // shape is the only signal there), false for ordinary and 15-23 unknown
  // receivers (renaming an ordinary class whose own name ends in "+0x<hex>"
  // would corrupt it and break its join with the JVMTI-sourced class record).
  // On success returns true, fills *out_class_id
  // with the class id and *out_hidden with the name heuristic on the final
  // stored name. `buf` is a working area used internally;
  // its contents on return are unspecified.
  bool resolveVTableReceiver(VMSymbol *sym, char *buf, size_t bufsize,
                             u32 *out_class_id, bool normalize_hidden, bool *out_hidden);

  // Cache wrapper: look up Symbol* in _vtable_receiver_cache; on miss,
  // resolve via resolveVTableReceiver and cache the result (`bci` decides
  // whether the hidden-name normalisation runs, and which hidden verdict
  // feeds Method.hidden). On any
  // resolution failure (SafeAccess fault, length out of range, non-printable
  // bytes) returns the sentinel "<unresolved_vtable_receiver>" class_id and
  // increments VTABLE_RECEIVER_RESOLVE_FAILED.
  VTableReceiverEntry resolveVTableReceiverCached(void *sym, jint bci);

  // The MethodMap entry `frame` belongs to. Factored out so resolveMethod()'s
  // unprotected fast path and fillMethod()'s protected slow path can never
  // disagree about which entry a frame maps to -- ASGCT_CallFrame's method_id /
  // native_function_name / packed_remote_frame / method fields are a union, so
  // the bci branching below is the only thing that gives the payload a meaning.
  //
  // Reads the union's *value* only: MethodMap::makeKey() hashes a pointer, it
  // never dereferences it. So for every bci except BCI_VTABLE_RECEIVER* -- whose
  // class_id the caller must resolve from a VMSymbol* first -- computing a key
  // touches no VM metadata and cannot fault.
  unsigned long methodKey(const ASGCT_CallFrame &frame, jmethodID method_id,
                          jint bci, u32 vtable_class_id, bool vtable_hidden);
  // Resolves and fills in the MethodInfo for `frame`. This is the part that
  // reads VM metadata and may therefore fault; resolveMethod() wraps it in the
  // sigsetjmp/siglongjmp window.
  MethodInfo *fillMethod(ASGCT_CallFrame &frame, jmethodID method_id, jint bci,
                         ProfiledThread* const prof_thread);
  // The row for a raw Method* frame, resolved and filled at most once per
  // distinct method and tag per dump, or the unknown row if it is refused.
  MethodInfo *fillRawMethod(const ASGCT_CallFrame &frame);

  // Materializes _unknown_method for this dump (filling it on first use) and
  // returns it.
  MethodInfo *unknownMethod();

public:
  Lookup(Recording *rec, MethodMap *method_map, StringDictionary *classes,
         ClassHiddenOverrides *class_hidden = nullptr)
      : _rec(rec), _method_map(method_map), _classes(classes),
        _class_hidden(class_hidden), _packages(), _symbols() {}

  MethodInfo *resolveMethod(ASGCT_CallFrame &frame);
  // Counts one written frame that resolved to mi, if it is the "<unloaded>"
  // sentinel or the shared unknown row; per frame, not weighted by samples.
  // Recording::writeStackTrace() calls it once per frame of each trace.
  void countUnresolvedFrame(const MethodInfo *mi) const;
  bool isClassHidden(u32 class_id, const char *name) const;
  u32 getPackage(const char *class_name);
  u32 getSymbol(const char *name);
};

class FlightRecorder {
  friend class FlightRecorderTestAccessor;
  friend Profiler;
#ifdef UNIT_TEST
  friend class FlightRecorderTestAccessor;
  friend class ProfilerTestAccessor;
#endif

private:
  std::string _filename;
  Arguments _args;

  SpinLock _rec_lock;
  Recording* _rec;
  int _uncertain_create_fd = -1;

  Error newRecording(bool reset);
  bool recoverThreadTableCapacity();

public:
  FlightRecorder() : _rec(NULL) {}
  Error start(Arguments &args, bool reset);
  Error stop();
  // Normal-thread query: recorder contention must not be classified as quarantine.
  bool outputQuarantined();
  Error dump(const char *filename, const int length);
  // Returns whether the closed-epoch map has reached its prune threshold.
  bool wallClockEpoch(int lock_index, WallClockEpochEvent *event);
  void pruneWallEpochs(const WallClockBlockTracker::EpochStarts& pending);
  void recordTraceRoot(int lock_index, int tid, TraceRootEvent *event);
  void recordQueueTime(int lock_index, int tid, QueueTimeEvent *event);
  bool recordTaskBlock(int lock_index, int tid, TaskBlockEvent *event
                       TASK_BLOCK_DIAGNOSTIC_ONLY(, const TaskBlockDiagnosticRecord* diagnostic = nullptr,
                                                  TaskBlockStage* rejection = nullptr));

  bool active() const { return _rec != NULL; }

  bool recordEvent(int lock_index, int tid, u64 call_trace_id, int event_type,
                   Event *event);
  bool recordWallSample(int lock_index, int tid, u64 call_trace_id,
                       ExecutionEvent *event, const Context &context);

  // Emit a BCI_CPU / BCI_WALL sample with no stack-trace attached to our
  // recording. `correlation_id` is the same jlong passed to the HotSpot
  // RequestStackTrace extension so downstream tooling can join our event with
  // the JVM-emitted jdk.StackTraceRequest.
  bool recordEventDelegated(int lock_index, int tid, u64 correlation_id,
                            int event_type, Event *event);

  void recordLog(LogLevel level, const char *message, size_t len);

  void recordDatadogSetting(int lock_index, int length, const char *name,
                            const char *value, const char *unit);

  void recordHeapUsage(int lock_index, long value, bool live);

  // Mirrors recordHeapUsage()'s shape exactly - ReferenceChainAbandonedEvent
  // is not stack-sample-shaped (no tid/call_trace_id), same as HeapUsage.
  // Called from the profiler's dump-time abandoned-event drain,
  // wired from Profiler::dump() the same way LivenessTracker::flush() is.
  void recordReferenceChainAbandoned(int lock_index,
                                     ReferenceChainAbandonedEvent *event);

  // Mirrors recordReferenceChainAbandoned() above exactly, for
  // ReferenceChainEvent instead. Called from the profiler's dump()-time
  // writer, itself called from Profiler::dump()'s drain loop over
  // the engine's resolved-chain cache snapshot: the BFS
  // scheduling thread only caches resolved chains and each dump re-emits
  // the cache, so chain events
  // are written on dump()'s own thread, not from the tracker thread, and
  // unlike recordReferenceChainAbandoned() (unbounded retry budget per
  // event) the batch shares one deadline (see the writer's contract in
  // Profiler - the drain batch, not each event, owns the retry budget).
  void recordReferenceChain(int lock_index, ReferenceChainEvent *event);
};

#endif // _FLIGHTRECORDER_H
