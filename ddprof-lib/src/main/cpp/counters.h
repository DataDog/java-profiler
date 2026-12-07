/*
 * Copyright 2023, 2026 Datadog, Inc
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef JAVA_PROFILER_LIBRARY_COUNTERS_H
#define JAVA_PROFILER_LIBRARY_COUNTERS_H

#include "arch.h"
#include <cstring>
#include <vector>

#define DD_COUNTER_TABLE(X)                                                    \
  X(DICTIONARY_BYTES, "dictionary_bytes")                                      \
  X(DICTIONARY_CLASSES_BYTES, "dictionary_classes_bytes")                      \
  X(DICTIONARY_ENDPOINTS_BYTES, "dictionary_endpoints_bytes")                  \
  X(DICTIONARY_CONTEXT_BYTES, "dictionary_context_bytes")                      \
  X(DICTIONARY_PAGES, "dictionary_pages")                                      \
  X(DICTIONARY_CLASSES_PAGES, "dictionary_classes_pages")                      \
  X(DICTIONARY_ENDPOINTS_PAGES, "dictionary_endpoints_pages")                  \
  X(DICTIONARY_CONTEXT_PAGES, "dictionary_context_pages")                      \
  X(DICTIONARY_KEYS, "dictionary_keys")                                        \
  X(DICTIONARY_CLASSES_KEYS, "dictionary_classes_keys")                        \
  X(DICTIONARY_ENDPOINTS_KEYS, "dictionary_endpoints_keys")                    \
  X(DICTIONARY_CONTEXT_KEYS, "dictionary_context_keys")                        \
  X(DICTIONARY_KEYS_BYTES, "dictionary_keys_bytes")                            \
  X(DICTIONARY_CLASSES_KEYS_BYTES, "dictionary_classes_keys_bytes")            \
  X(DICTIONARY_ENDPOINTS_KEYS_BYTES, "dictionary_endpoints_keys_bytes")        \
  X(DICTIONARY_CONTEXT_KEYS_BYTES, "dictionary_context_keys_bytes")            \
  X(DICTIONARY_ARENA_WASTE_BYTES, "dictionary_arena_waste_bytes")              \
  X(DICTIONARY_CLASSES_ARENA_WASTE_BYTES, "dictionary_classes_arena_waste_bytes")     \
  X(DICTIONARY_ENDPOINTS_ARENA_WASTE_BYTES, "dictionary_endpoints_arena_waste_bytes") \
  X(DICTIONARY_CONTEXT_ARENA_WASTE_BYTES, "dictionary_context_arena_waste_bytes")     \
  X(DICTIONARY_DRAIN_TIMEOUTS, "dictionary_drain_timeouts")                    \
  X(REFCOUNT_NESTED_OVERFLOW, "refcount_nested_overflow")                      \
  X(DICTIONARY_ID_CONFLICTS, "dictionary_id_conflicts")                        \
  X(CLASS_MAP_AT_CAPACITY, "class_map_at_capacity_drops")                      \
  X(CONTEXT_STORAGE_BYTES, "context_storage_bytes")                            \
  X(CONTEXT_STORAGE_PAGES, "context_storage_pages")                            \
  X(CONTEXT_BOUNDS_MISS_INITS, "context_bounds_miss_inits")                    \
  X(CONTEXT_BOUNDS_MISS_GETS, "context_bounds_miss_gets")                      \
  X(CONTEXT_NULL_PAGE_GETS, "context_null_page_gets")                          \
  X(CONTEXT_ALLOC_FAILS, "context_alloc_fails")                                \
  /* ActiveRootTable acquisitions that joined a group as an alien (all ways    \
   * held by other roots, or owners saturated): the group reports 0. */        \
  X(CPA_ROOT_SLOT_CONTENDED, "cpa_root_slot_contended")                        \
  /* Acquisitions that also found the alien count saturated. The thread        \
   * retries on each activation, so this counts attempts, not threads. */      \
  X(CPA_ROOT_UNTRACKED, "cpa_root_untracked")                                  \
  /* LogicalTask/LogicalEdge writes. DELAYED: retried past a held lock.        \
   * DROPPED: not written; THREAD_TABLE_FULL: of those, still full after one   \
   * recovery. RECOVERIES: thread-table recoveries these writers ran. */       \
  X(CPA_LOGICAL_EVENTS_DELAYED, "cpa_logical_events_delayed")                  \
  X(CPA_LOGICAL_EVENTS_DROPPED, "cpa_logical_events_dropped")                  \
  X(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL,                                      \
    "cpa_logical_events_thread_table_full")                                    \
  X(CPA_THREAD_TABLE_RECOVERIES, "cpa_thread_table_recoveries")                \
  /* LogicalTask events that arrived with end before start and were written    \
   * with end = start (clock skew between the threads that took the ticks). */ \
  X(CPA_LOGICAL_TASK_CLAMPED, "cpa_logical_task_clamped")                      \
  /* Unpark targets the tracer's bounded unpark-state map refused; the tracer   \
   * adds one per refusal, so a trace's unlinked waits can be told from drops. */ \
  X(CPA_UNPARK_STATES_REFUSED, "cpa_unpark_states_refused")                    \
  /* LogicalEdge events written without their completer thread because the     \
   * stripe's thread table was full: the edge is kept, the field reads null. */ \
  X(CPA_LOGICAL_EDGE_COMPLETER_DROPPED, "cpa_logical_edge_completer_dropped")  \
  X(CALLTRACE_STORAGE_BYTES, "calltrace_storage_bytes")                        \
  X(CALLTRACE_STORAGE_TRACES, "calltrace_storage_traces")                      \
  X(LINEAR_ALLOCATOR_BYTES, "linear_allocator_bytes")                          \
  X(LINEAR_ALLOCATOR_CHUNKS, "linear_allocator_chunks")                        \
  X(NATIVE_MEM_LIVE_BYTES, "native_mem_live_bytes")                            \
  X(NATIVE_MEM_MAX_BYTES, "native_mem_max_bytes")                              \
  X(NATIVE_MEM_AVG_BYTES, "native_mem_avg_bytes")                              \
  /* Process-wide malloc arena state, from glibc's own accounting. These are   \
   * NOT profiler memory and deliberately are not NM_* categories: those must  \
   * partition the profiler's own allocations (see nativeMem.h), and arena     \
   * slack is mostly other subsystems' chunks stranded by interleaving, so it  \
   * is not attributable to any profiler allocation. Reported so that the      \
   * allocator's own overhead is visible rather than folded into a "profiler   \
   * cost" figure -- it differs substantially between glibc, tcmalloc and      \
   * jemalloc. Sampled on the JFR flush path only: mallinfo2() walks every     \
   * arena taking locks, so it is neither cheap nor async-signal-safe. */      \
  X(MALLOC_ARENA_BYTES, "malloc_arena_bytes")                                  \
  X(MALLOC_IN_USE_BYTES, "malloc_in_use_bytes")                                \
  X(MALLOC_FREE_HELD_BYTES, "malloc_free_held_bytes")                          \
  X(MALLOC_TRIMMABLE_BYTES, "malloc_trimmable_bytes")                          \
  X(MALLOC_MMAP_BYTES, "malloc_mmap_bytes")                                    \
  X(THREAD_IDS_COUNT, "thread_ids_count")                                      \
  X(THREAD_NAMES_COUNT, "thread_names_count")                                  \
  X(THREAD_FILTER_PAGES, "thread_filter_pages")                                \
  X(THREAD_FILTER_BYTES, "thread_filter_bytes")                                \
  X(THREAD_REGISTRY_CAPACITY_EXHAUSTED, "thread_registry_capacity_exhausted")  \
  X(THREAD_REGISTRY_INDEX_FAILURES, "thread_registry_index_failures")          \
  X(THREAD_REGISTRY_HOOK_REREGISTRATION, "thread_registry_hook_reregistration") \
  X(THREAD_REGISTRY_BLOCK_GENERATION_SATURATED, "thread_registry_block_generation_saturated") \
  X(THREAD_REGISTRY_UNREGISTER_ACTIVE_BLOCK_RUN, "thread_registry_unregister_active_block_run") \
  X(JMETHODID_SKIPPED, "jmethodid_skipped_count")                              \
  /* Why a method counted in jmethodid_skipped_count was written as            \
   * "<unloaded>"; exactly one per skip. */                                    \
  X(METHOD_RESOLVE_SKIPPED_INVALID_ID, "method_resolve_skipped_invalid_id")    \
  X(METHOD_RESOLVE_SKIPPED_JVMTI_ERROR, "method_resolve_skipped_jvmti_error")  \
  X(METHOD_RESOLVE_SKIPPED_UNREADABLE_NAME,                                    \
    "method_resolve_skipped_unreadable_name")                                  \
  /* Stack frames written as "<unloaded>" or as the shared "unknown" row,      \
   * one per frame of each distinct trace a dump writes. */                    \
  X(METHOD_RESOLVE_FRAMES_UNLOADED, "method_resolve_frames_unloaded")          \
  X(METHOD_RESOLVE_FRAMES_UNKNOWN, "method_resolve_frames_unknown")            \
  X(CODECACHE_NATIVE_SIZE_BYTES, "codecache_native_size_bytes")                \
  X(CODECACHE_NATIVE_COUNT, "native_codecache_count")                          \
  X(CODECACHE_RUNTIME_STUBS_SIZE_BYTES, "codecache_runtime_stubs_size_bytes")  \
  X(AGCT_NOT_REGISTERED_IN_TLS, "agct_not_registered_in_tls")                  \
  X(AGCT_NOT_JAVA, "agct_not_java")                                            \
  X(AGCT_NATIVE_NO_JAVA_CONTEXT, "agct_native_no_java_context")                \
  X(AGCT_BLOCKED_IN_VM, "agct_blocked_in_vm")                                  \
  X(SKIPPED_WALLCLOCK_UNWINDS, "skipped_wallclock_unwinds")                    \
  X(WC_PRECHECK_REGISTRY_LOOKUPS, "wc_precheck_registry_lookups")             \
  X(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED, "wc_precheck_registry_probe_exhausted") \
  X(WC_PRECHECK_CANDIDATES_REJECTED, "wc_precheck_candidates_rejected")       \
  X(WC_SIGNAL_SUPPRESSED_OWNED_BLOCK, "wc_signals_suppressed_owned_block")     \
  X(WC_UNOWNED_BLOCKED_SUPPRESSED, "wc_unowned_blocked_suppressed")            \
  X(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED, "wc_unowned_blocked_trace_preservation_failed") \
  X(WC_UNOWNED_BLOCKED_TAIL_RECORDED, "wc_unowned_blocked_tail_recorded") \
  X(WC_UNOWNED_TAIL_DROPPED_AT_STOP, "wc_unowned_tail_dropped_at_stop")        \
  X(WC_UNOWNED_BLOCKED_RECORDED, "wc_unowned_blocked_recorded")                \
  X(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE, "wc_unowned_context_snapshot_unavailable") \
  X(WC_UNOWNED_CONTEXT_ALLOCATION_FAILED, "wc_unowned_context_allocation_failed") \
  X(WC_SIGNAL_QUEUE_FULL, "wc_signals_queue_full")                             \
  X(TASK_BLOCK_EMITTED, "task_block_emitted")                                 \
  X(TASK_BLOCK_SKIPPED_TRACE_CONTEXT, "task_block_skipped_trace_context")     \
  X(TASK_BLOCK_SKIPPED_CONTEXT_WINDOW, "task_block_skipped_context_window")   \
  X(TASK_BLOCK_SKIPPED_TOO_SHORT, "task_block_skipped_too_short")             \
  X(TASK_BLOCK_SKIPPED_JVM_INTERNAL_THREAD, "task_block_skipped_jvm_internal_thread") \
  X(TASK_BLOCK_THRESHOLD_INVALID, "task_block_threshold_invalid")             \
  X(TASK_BLOCK_STACK_CAPTURE_FAILED, "task_block_stack_capture_failed")      \
  X(TASK_BLOCK_RECORD_FAILED, "task_block_record_failed")                     \
  X(TASK_BLOCK_DROPPED_ROTATION, "task_block_dropped_rotation")               \
  X(TASK_BLOCK_DROPPED_ADMISSION, "task_block_dropped_admission")             \
  X(TASK_BLOCK_SKIPPED_THREAD_MISMATCH, "task_block_skipped_thread_mismatch") \
  X(TASK_BLOCK_ROTATION_TIMEOUT, "task_block_rotation_timeout")               \
  X(TASK_BLOCK_VIRTUAL_THREAD_DETECTION_FAILED, "task_block_virtual_thread_detection_failed") \
  X(TASK_BLOCK_RECOVERED_ABANDONED, "task_block_recovered_abandoned")         \
  X(TASK_BLOCK_VIRTUAL_THREAD_POOL_FULL, "task_block_virtual_thread_pool_full") \
  X(TASK_BLOCK_VIRTUAL_EMITTED, "task_block_virtual_emitted")                 \
  X(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING, "task_block_virtual_skipped_before_recording") \
  X(TASK_BLOCK_CPA_WAIT_REFUSED, "task_block_cpa_wait_refused")               \
  X(TASK_BLOCK_CPA_WAIT_DROPPED, "task_block_cpa_wait_dropped")               \
  X(TASK_BLOCK_STATE_ALLOC_FAILED, "task_block_state_alloc_failed")           \
  X(BLOCK_ENTER_SKIPPED_TRACE_CONTEXT, "block_enter_skipped_trace_context")   \
  X(UNWINDING_TIME_ASYNC, "unwinding_ticks_async")                             \
  X(UNWINDING_TIME_JVMTI, "unwinding_ticks_jvmti")                             \
  X(ALLOC_STACK_VM, "alloc_stack_vm")                                          \
  X(ALLOC_STACK_VIRTUAL_THREAD, "alloc_stack_virtual_thread")                 \
  X(ALLOC_STACK_VM_FALLBACK, "alloc_stack_vm_fallback")                        \
  /* VERIFIED counts completed comparisons, including mismatches. */           \
  X(ALLOC_STACK_VERIFIED, "alloc_stack_verified")                              \
  X(ALLOC_STACK_MISMATCH, "alloc_stack_mismatch")                              \
  X(CALLTRACE_STORAGE_DROPPED, "calltrace_storage_dropped_traces")             \
  X(CALLTRACE_STORAGE_EXPANSION_SKIPPED, "calltrace_storage_expansion_skipped") \
  X(LINE_NUMBER_TABLES, "line_number_tables")                                  \
  X(LINE_NUMBER_TABLE_UNREADABLE, "line_number_table_unreadable")              \
  /* Raw frames' line number tables dropped because malloc() failed. */      \
  X(LINE_NUMBER_TABLE_ALLOC_FAILED, "line_number_table_alloc_failed")          \
  X(REMOTE_SYMBOLICATION_FRAMES, "remote_symbolication_frames")                \
  X(REMOTE_SYMBOLICATION_LIBS_WITH_BUILD_ID, "remote_symbolication_libs_with_build_id") \
  X(REMOTE_SYMBOLICATION_BUILD_ID_CACHE_HITS, "remote_symbolication_build_id_cache_hits") \
  X(VTABLE_RECEIVER_RESOLVE_FAILED, "vtable_receiver_resolve_failed")           \
  X(THREAD_ENTRY_MARK_DETECTIONS, "thread_entry_mark_detections")              \
  X(WALKVM_THREAD_INACCESSIBLE, "walkvm_thread_inaccessible")                  \
  X(WALKVM_ANCHOR_NULL, "walkvm_anchor_null")                                  \
  X(WALKVM_CACHED_NOT_JAVA, "walkvm_cached_not_java")                          \
  X(WALKVM_NO_VMTHREAD, "walkvm_no_vmthread")                                  \
  X(WALKVM_VMTHREAD_OK, "walkvm_vmthread_ok")                                  \
  X(WALKVM_ANCHOR_USED_INLINE, "walkvm_anchor_used_inline")                    \
  X(WALKVM_ANCHOR_FALLBACK, "walkvm_anchor_fallback")                          \
  X(WALKVM_CODEH_NO_VM, "walkvm_codeh_no_vm")                                  \
  X(WALKVM_DEPTH_ZERO, "walkvm_depth_zero")                                    \
  X(WALKVM_HIT_CODEHEAP, "walkvm_hit_codeheap")                                \
  X(WALKVM_DEOPT_ORIGINAL_PC, "walkvm_deopt_original_pc")                      \
  X(WALKVM_ANCHOR_FALLBACK_FAIL, "walkvm_anchor_fallback_fail")                \
  X(WALKVM_ANCHOR_CONSUMED, "walkvm_anchor_consumed")                          \
  X(WALKVM_BREAK_INTERPRETED, "walkvm_break_interpreted")                      \
  X(WALKVM_BREAK_COMPILED, "walkvm_break_compiled")                            \
  X(WALKVM_JAVA_FRAME_OK, "walkvm_java_frame_ok")                            \
  X(WALKVM_ANCHOR_INLINE_NO_ANCHOR, "walkvm_anchor_inline_no_anchor")        \
  X(WALKVM_ANCHOR_INLINE_NO_SP, "walkvm_anchor_inline_no_sp")                \
  X(WALKVM_ANCHOR_INLINE_BAD_SP, "walkvm_anchor_inline_bad_sp")              \
  X(WALKVM_SAVED_ANCHOR_USED, "walkvm_saved_anchor_used")                    \
  X(WALKVM_STUB_GENERIC_UNWIND, "walkvm_stub_generic_unwind")                \
  X(WALKVM_STUB_FRAMESIZE_FALLBACK, "walkvm_stub_framesize_fallback")        \
  /* AArch64 precomputed stub unwind info (see hotspot/stubUnwindInfo.h):      \
   * CLASSIFIED/UNCLASSIFIED count stubs at DynamicCodeGenerated time; HIT      \
   * counts handler unwinds that used a precomputed phase; FALLBACK counts      \
   * handler unwinds that had info available but could not apply it (no         \
   * registered info, PC outside the classified range, SU_UNSUPPORTED phase,    \
   * or a failed fp/sp sanity guard) and used the legacy heuristics instead;    \
   * REGISTRATION_FAILED counts stubs whose info could not be registered      \
   * because the registry could not grow. */                                   \
  X(WALKVM_STUB_INFO_CLASSIFIED, "walkvm_stub_info_classified")              \
  X(WALKVM_STUB_INFO_UNCLASSIFIED, "walkvm_stub_info_unclassified")          \
  X(WALKVM_STUB_INFO_HIT, "walkvm_stub_info_hit")                            \
  X(WALKVM_STUB_INFO_FALLBACK, "walkvm_stub_info_fallback")                  \
  X(WALKVM_STUB_INFO_REGISTRATION_FAILED, "walkvm_stub_info_registration_failed") \
  /* Runtime-stub lookups (JitCodeCache::findRuntimeStub/findRuntimeStubInfo)  \
   * that returned "not found" without searching because a registration held  \
   * the stubs lock exclusively; the stack walk continued with its             \
   * stub-not-found fallback. */                                               \
  X(STUB_LOOKUP_LOCK_UNAVAILABLE, "stub_lookup_lock_unavailable")            \
  X(WALKVM_FP_CHAIN_ATTEMPT, "walkvm_fp_chain_attempt")                      \
  X(WALKVM_FP_CHAIN_REACHED_CODEHEAP, "walkvm_fp_chain_reached_codeheap")    \
  X(WALKVM_ANCHOR_NOT_IN_JAVA,  "walkvm_anchor_not_in_java")                   \
  X(WALKVM_CONT_BARRIER_HIT,    "walkvm_cont_barrier_hit")                     \
  X(WALKVM_ENTER_SPECIAL_HIT,   "walkvm_enter_special_hit")                    \
  X(WALKVM_CONT_SPECULATIVE_HIT,"walkvm_cont_speculative_hit")                 \
  X(WALKVM_CONT_ENTRY_NULL,     "walkvm_cont_entry_null")                      \
  X(NATIVE_LIBS_DROPPED, "native_libs_dropped")                                \
  X(SIGACTION_PATCHED_LIBS, "sigaction_patched_libs")                          \
  X(SIGACTION_INTERCEPTED, "sigaction_intercepted")                            \
  X(CTIMER_SIGNAL_OWN, "ctimer_signal_own")                                    \
  X(CTIMER_SIGNAL_FOREIGN, "ctimer_signal_foreign")                            \
  X(WALLCLOCK_SIGNAL_OWN, "wallclock_signal_own")                              \
  X(WALLCLOCK_SIGNAL_FOREIGN, "wallclock_signal_foreign")                      \
  X(JVMTI_STACKS_INIT_OK, "jvmti_stacks_init_ok")                             \
  X(JVMTI_STACKS_INIT_FAILED, "jvmti_stacks_init_failed")                     \
  X(JVMTI_STACKS_REQUESTED, "jvmti_stacks_requested")                         \
  X(NATIVE_TRACE_HOOK_PREFIX_NOT_FOUND, "native_trace_hook_prefix_not_found") \
  X(NATIVE_HOOK_MARK_RESOLVE_FAILED, "native_hook_mark_resolve_failed")       \
  X(NATIVE_IO_STANDARD_HOOKS_PATCHED, "native_io_standard_hooks_patched")     \
  X(NATIVE_IO_IBM_BRIDGE_HOOKS_PATCHED, "native_io_ibm_bridge_hooks_patched") \
  X(NATIVE_IO_NETTY_IMAGES_SKIPPED, "native_io_netty_images_skipped")         \
  X(JVMTI_STACKS_FAILED_WRONG_PHASE, "jvmti_stacks_failed_wrong_phase")       \
  X(JVMTI_STACKS_FAILED_OTHER, "jvmti_stacks_failed_other")                  \
  /* Delegated stacks dropped at slot-lock. Rec-lock drops from all recording  \
   * paths (delegated and direct) go into SAMPLES_DROPPED_REC_LOCK. */         \
  X(JVMTI_STACKS_DROPPED_LOCK, "jvmti_stacks_dropped_lock")                   \
  X(JVMTI_STACKS_DROPPED_NON_JAVA, "jvmti_stacks_dropped_non_java")           \
  X(SAMPLES_DROPPED_REC_LOCK, "samples_dropped_rec_lock")                     \
  X(SAMPLES_DROPPED_THREAD_LOCAL, "samples_dropped_thread_local")             \
  /* Sampled native allocations not recorded: the thread was exit-marked or  \
   * already inside a CriticalSection (the profiler's own allocation). */     \
  X(MALLOC_SAMPLES_DROPPED, "malloc_samples_dropped")                         \
  X(SAFECOPY_FAILED, "safecopy_failed")                                       \
  X(SAFECSTRING_FAILED, "safecstring_failed")                                 \
  X(SAFEFETCH_FAILED, "safefetch_failed")                                     \
  X(SAFESTORE_FAILED, "safestore_failed")                                     \
  X(ANCHOR_RESTORE_FAILED, "anchor_restore_failed")                           \
  /* Every siglongjmp recovery, from any protected window, counted centrally  \
   * in Profiler::checkFault(). */                                            \
  X(STACKWALK_LONGJMP_RECOVERED, "stackwalk_longjmp_recovered")               \
  /* Dump-time method resolution failures. The frame serializes as "unknown". */ \
  X(METHOD_RESOLVE_FAULT_RECOVERED, "method_resolve_fault_recovered")         \
  /* Symbol length/body rejected during the same resolution: unreadable body,  \
   * empty (recycled slot), or over MAX_SYMBOL_LEN. A name that merely exceeds \
   * the fixed inline buffers in ResolvedMethod (hotspotSupport.h) still     \
   * resolves via its malloc fallback and does not land here. The frame        \
   * serializes as "unknown". */                                               \
  X(METHOD_RESOLVE_SYMBOL_UNREADABLE, "method_resolve_symbol_unreadable")     \
  /* fjmethodid=lazy resolution outcomes. UNLOADED: the frame's class is not \
   * among the classes the dump pins (unloaded since the sample, or the      \
   * holder read from a freed Method* is garbage). NOT_CURRENT: the class  \
   * is alive but the Method* is not among its current methods (freed or    \
   * redefined). Both                                                        \
   * serialize as "unknown". RESOLVED: raw frames whose names were read from  \
   * VM metadata, once per method and tag per dump. */                        \
  X(METHOD_RESOLVE_LAZY_UNLOADED, "method_resolve_lazy_unloaded")             \
  X(METHOD_RESOLVE_LAZY_NOT_CURRENT, "method_resolve_lazy_not_current")       \
  /* CLASS_TOO_LARGE: like NOT_CURRENT, but the Method* was not at its      \
   * idnum's index and the class has too many methods to scan               \
   * (VMKlass::MAX_METHODS_SCANNED), so it may well be current; serializes  \
   * as "unknown". */                                                        \
  X(METHOD_RESOLVE_LAZY_CLASS_TOO_LARGE, "method_resolve_lazy_class_too_large") \
  X(METHOD_RESOLVE_LAZY_RESOLVED, "method_resolve_lazy_resolved")             \
  /* STALE: the class now at the frame's holder address is a different load \
   * (its trace ID differs); serializes as "unknown".                        \
   * UNTAGGABLE: a Method* using address bits the raw-frame tag needs, or   \
   * an unreadable holder trace ID; the frame is stored as not walkable. */  \
  X(METHOD_RESOLVE_LAZY_STALE, "method_resolve_lazy_stale")                   \
  /* REDEFINED: raw frame of a class that has been redefined (its Method*s   \
   * may have been freed and reused); serializes as "unknown". */            \
  X(METHOD_RESOLVE_LAZY_REDEFINED, "method_resolve_lazy_redefined")           \
  /* UNREADABLE: the frame's Method* no longer leads to a holder Klass* and  \
   * ConstMethod (the metadata was freed when its class was unloaded, or the \
   * read faulted), so no class could even be looked up; serializes as      \
   * "unknown". Under class churn this is most of the frames lost. */        \
  X(METHOD_RESOLVE_LAZY_UNREADABLE, "method_resolve_lazy_unreadable")         \
  /* Classes marked by the redefinition hooks (once per class per          \
   * redefine/retransform call). */                                          \
  X(KLASS_REGISTRY_REDEFINITIONS_MARKED, "klass_registry_redefinitions_marked") \
  /* Gauge, set by each dump that resolves lazy raw frames: loaded classes  \
   * whose trace ID no longer fits in a raw frame's 25-bit tag. Nonzero means trace-ID tags of two classes \
   * can now collide: a frame sampled from an unloaded class could then, if  \
   * a newer class also took over its Method* memory, resolve to that        \
   * class's method. */                                                      \
  X(KLASS_TRACE_ID_BEYOND_TAG_RANGE, "klass_trace_id_beyond_tag_range")       \
  /* Gauges, set by each dump that resolves lazy raw frames: the classes it \
   * pinned (array classes included), and the nanoseconds it took to collect \
   * their Klass*s. */                                                        \
  X(LAZY_DUMP_CLASSES, "lazy_dump_classes")                                   \
  X(LAZY_DUMP_PIN_NS, "lazy_dump_pin_ns")                                     \
  /* Raw Method* frame occurrences answered from Lookup's per-dump cache    \
   * instead of resolving them again. */                                     \
  X(RAW_FRAME_RESOLVE_CACHE_HITS, "raw_frame_resolve_cache_hits")             \
  /* Redefinitions whose mark could not be recorded (no memory for it);     \
   * every lazy frame is refused for the rest of the process once this is   \
   * nonzero. */                                                             \
  X(KLASS_REGISTRY_ADD_FAILED, "klass_registry_add_failed")                   \
  /* Gauges: KlassRegistry's table slots (24 B each; NMT does not see the    \
   * table) and occupied slots, live or dead. It holds only redefined        \
   * classes. PURGED: dead entries dropped when the table was rebuilt. */    \
  X(KLASS_REGISTRY_CAPACITY, "klass_registry_capacity")                       \
  X(KLASS_REGISTRY_ENTRIES, "klass_registry_entries")                         \
  X(KLASS_REGISTRY_PURGED, "klass_registry_purged")                           \
  X(WALKVM_RAW_FRAME_UNTAGGABLE, "walkvm_raw_frame_untaggable")               \
  /* Gauge, set at each fjmethodid=lazy start: the Klass::_trace_id offset  \
   * raw frames are tagged with, or -1 if it was not found (lazy mode then    \
   * falls back to fjmethodid=false). 0 if lazy mode was never requested. */  \
  X(KLASS_TRACE_ID_OFFSET, "klass_trace_id_offset")                           \
  /* Strict subset of SAMPLES_DROPPED_THREAD_LOCAL, not an independent count: \
   * ThreadLocalDataPool::claim() increments this on capacity exhaustion, and \
   * every acquireCurrent() caller that gets nullptr back -- for this or any  \
   * other reason -- separately increments SAMPLES_DROPPED_THREAD_LOCAL too.  \
   * So every pool-exhaustion drop bumps both counters together; the two     \
   * should be subtracted (thread_local_pool_exhausted from                  \
   * samples_dropped_thread_local) to isolate non-pool priming drops, never  \
   * summed. */                                                              \
  X(SAMPLES_DROPPED_TLS_POOL_EXHAUSTED, "thread_local_pool_exhausted")        \
  /* Lookup::resolveMethod() calls that dropped method resolution,            \
   * because no ProfiledThread could be allocated for the dump thread (OOM):  \
   * there is nowhere to publish a landing pad. Expected to stay at 0. */     \
  X(METHOD_RESOLUTION_DROPPED_TLS, "method_resolution_dropped_tls")           \
  /* writeElement() guards against a corrupted/dangling JfrMetadata tree.     \
   * Root cause is still unconfirmed, so these counters are the durable       \
   * signal for spotting a recurrence. */                                     \
  X(METADATA_TREE_NULL_CHILD, "metadata_tree_null_child")                     \
  X(METADATA_TREE_DEPTH_EXCEEDED, "metadata_tree_depth_exceeded")             \
  /* A reference-chain event could not be retained for a future dump: a      \
   * bounded cache or queue was full, or invalidation overflow cleared the    \
   * resolved-chain cache to avoid emitting stale output. */                  \
  X(REFERENCE_CHAIN_EVENTS_DROPPED, "reference_chain_events_dropped")         \
  /* A deferred REBUILD invalidation was dropped because the pending buffer   \
   * was full - unlike an EVICT, this is self-healing (a later path change or \
   * correlation re-queues it) and keeps the cached chain, so it is counted   \
   * separately from REFERENCE_CHAIN_EVENTS_DROPPED. */                      \
  X(REFERENCE_CHAIN_REBUILDS_DROPPED, "reference_chain_rebuilds_dropped")     \
  /* ReferenceChainTracker::releaseSearchTags() (referenceChains.cpp) failed  \
   * to call GetObjectsWithTags() for at least one batch - the search's tag   \
   * release is retried on a later call rather than proceeding, but this     \
   * counts how often that retry path is taken. */                           \
  X(REFERENCE_CHAIN_TAG_RELEASE_FAILED, "reference_chain_tag_release_failed") \
  /* Counts failed root-enumeration attempts, not abandoned searches.         \
   * Includes failures injected by debug tests. */                            \
  X(REFERENCE_CHAIN_ROOT_ENUM_ERRORS, "reference_chain_root_enum_errors")      \
  /* The profiler-side reference-chain writer could not acquire a            \
   * sample-record lock within its bounded retry budget and dropped the      \
   * already-dequeued datadog.ReferenceChain event for this dump - not       \
   * permanently lost, since ReferenceChainTracker::_resolved_chains (see    \
   * REFERENCE_CHAIN_EVENTS_DROPPED above) keeps the resolved chain cached   \
   * and re-emits it on a later dump while the leak candidate is still      \
   * live. */                                                                \
  X(REFERENCE_CHAIN_WRITE_DROPPED, "reference_chain_write_dropped")            \
  /* LivenessTracker urgency boost: admissions below the table cap vs.    \
   * admissions that hit the cap and fell back to the subsample ratio. */  \
  X(LIVENESS_URGENT_BOOST_ADMITS, "liveness_urgent_boost_admits")             \
  X(LIVENESS_URGENT_BOOST_BACKED_OFF, "liveness_urgent_boost_backed_off")     \
  /* FrontierTable's own calloc/realloc-backed storage (referenceChains.cpp) -   \
   * outside NMT's visibility since it bypasses os::malloc, so this is the only \
   * way to attribute its native RSS contribution. */                          \
  X(REFERENCE_CHAIN_FRONTIER_TABLE_BYTES, "reference_chain_frontier_table_bytes") \
  X(REFERENCE_CHAIN_FRONTIER_TABLE_CAPACITY, "reference_chain_frontier_table_capacity") \
  X(REFERENCE_CHAIN_CANDIDATE_COUNT, "reference_chain_candidate_count") \
  X(REFERENCE_CHAIN_CANDIDATES_FOUND, "reference_chain_candidates_found") \
  /* hasLeakSignal() gate evaluations refused while the OOM urgency latch is \
   * set and selectLeakCandidates() found zero candidates (a heap-wide leak no \
   * single klass explains). Counts evaluations (~1/s while latched), not episodes. */ \
  X(REFERENCE_CHAIN_URGENT_NO_CANDIDATE, "reference_chain_urgent_no_candidate") \
  /* Heap-floor seqlock: samples DROPPED when a writer claims a slot whose \
   * seq is still the sentinel - only possible if the ring lapped an \
   * in-flight writer (RING_SIZE concurrent writers; never under the \
   * single-writer onGC() contract). Defensive observability only. */ \
  X(HEAP_FLOOR_SAMPLE_DROPPED_OVERLAP, "heap_floor_sample_dropped_overlap") \
  /* Heap-floor seqlock: reads that exhausted HEAP_FLOOR_READ_ATTEMPTS without a consistent \
   * (used, seq) pair (also the emergency-band seed's seq_out==nullptr read; per exhausted read, \
   * never per attempt). Rising: overlapping writers pin the newest slot. */ \
  X(HEAP_FLOOR_READ_UNSTABLE, "heap_floor_read_unstable") \
  /* admitStaticFieldRoots() per-class non-static quota: non-STATIC_FIELD \
   * edges (CONSTANT_POOL, INTERFACE, SUPERCLASS, CLASS_LOADER, ...) that \
   * were dropped because the class already hit \
   * STATIC_FIELD_SWEEP_NON_STATIC_CAP_PER_CLASS. Total drops across all \
   * classes/laps — compare against kind_counts (k9 total) to gauge how \
   * much CP pressure the quota is absorbing. */ \
  X(REFERENCE_CHAIN_STATIC_SWEEP_NON_STATIC_DROPPED, "reference_chain_static_sweep_non_static_dropped") \
  /* Incremented once per class that hit the non-static cap at least once \
   * in a lap (on the first drop for that class). Distinguishes "a few fat \
   * outlier classes dropping many edges" from "systematic drops across \
   * almost all classes" — if this tracks the total class count per lap, \
   * the cap is too low; if it stays near zero, the cap is fine. */ \
  X(REFERENCE_CHAIN_STATIC_SWEEP_CLASSES_CAPPED, "reference_chain_static_sweep_classes_capped") \
  X(JFR_OUTPUT_FAILURES, "jfr_output_failures") \
  X(JFR_DELIVERIES_CERTIFIED, "jfr_deliveries_certified") \
  /* indexAnchorForRotation() fresh-queue overflow: a newly indexed anchor's    \
   * prioritized first look was lost, to a STATIC_ANCHOR_FRESH_CAP eviction or  \
   * to a rotation drain that exhausted its budget before the queue emptied -   \
   * the anchor keeps fair-tier coverage via _static_anchor_index, so this      \
   * gauges how often anchor bursts outpace the rotation drain. */              \
  X(REFERENCE_CHAIN_STATIC_FRESH_DROPPED, "reference_chain_static_fresh_dropped") \
  DD_COUNTER_TABLE_FAULT_INJECTION(X)                                          \
  DD_COUNTER_TABLE_FI_DEBUG(X)                                                 \
  DD_COUNTER_TABLE_SAMPLER_PERF(X)                                             \
  DD_COUNTER_TABLE_DEBUG(X)

// Fault-injection-only counter: number of faults actually injected. Only
// compiled in when __FAULT_INJECTION__ is defined, so it occupies no enum slot
// and adds no storage in normal builds.
#ifdef __FAULT_INJECTION__
#define DD_COUNTER_TABLE_FAULT_INJECTION(X)                                    \
  X(FAULTS_INJECTED, "faults_injected")
#else
#define DD_COUNTER_TABLE_FAULT_INJECTION(X)
#endif

// Fault-injection + debug only: faults injected while the current thread was
// NOT inside a walkVM siglongjmp-protected region. Such a site relies solely on
// safefetch (or would genuinely crash if the poisoned pointer is raw-dereferenced
// outside any recovery), so a non-zero value flags injection sites that are not
// covered by siglongjmp protection. Compiled in only when both __FAULT_INJECTION__
// and DEBUG are defined.
#if defined(__FAULT_INJECTION__) && defined(DEBUG)
#define DD_COUNTER_TABLE_FI_DEBUG(X)                                           \
  X(FAULTS_INJECTED_UNPROTECTED, "faults_injected_unprotected")
#else
#define DD_COUNTER_TABLE_FI_DEBUG(X)
#endif

// Sampler-performance-only counters: per-sampler elapsed ticks and sample
// count, accumulated by the SamplerPerfProbe RAII object (samplerPerf.h). Only
// compiled in when __SAMPLER_PERF__ is defined, so they occupy no enum slot and
// add no storage in normal builds.
//
// The two slots per sampler are emitted adjacently, in the same order as
// DD_SAMPLER_LIST in samplerPerf.h, which addresses them by offset as
// SAMPLER_TICKS_CPU + 2*id for the ticks and +1 for the count -- the same
// base-plus-offset scheme the DICTIONARY_* group uses. samplerPerf.h
// static_asserts that layout, so reordering these entries, or inserting an
// unrelated counter between them, is a compile error rather than silent
// misattribution.
#ifdef __SAMPLER_PERF__
#define DD_COUNTER_TABLE_SAMPLER_PERF(X)                                       \
  X(SAMPLER_TICKS_CPU, "sampler_ticks.cpu")                                    \
  X(SAMPLER_COUNT_CPU, "sampler_count.cpu")                                    \
  X(SAMPLER_TICKS_WALL, "sampler_ticks.wallclock")                             \
  X(SAMPLER_COUNT_WALL, "sampler_count.wallclock")                             \
  X(SAMPLER_TICKS_ALLOC, "sampler_ticks.alloc")                                \
  X(SAMPLER_COUNT_ALLOC, "sampler_count.alloc")                                \
  X(SAMPLER_TICKS_LIVENESS, "sampler_ticks.liveness")                          \
  X(SAMPLER_COUNT_LIVENESS, "sampler_count.liveness")                          \
  X(SAMPLER_TICKS_NATIVEMEM, "sampler_ticks.nativemem")                        \
  X(SAMPLER_COUNT_NATIVEMEM, "sampler_count.nativemem")                        \
  X(SAMPLER_TICKS_NATIVESOCKET, "sampler_ticks.nativesocket")                  \
  X(SAMPLER_COUNT_NATIVESOCKET, "sampler_count.nativesocket")
#else
#define DD_COUNTER_TABLE_SAMPLER_PERF(X)
#endif

// Debug-only counters: SafeAccess calls issued inside a siglongjmp-protected
// region. Fetch/copy/store calls there are redundant overhead; C-string checks
// are not. Not compiled into release builds, so they take no enum slot there.
#ifdef DEBUG
#define DD_COUNTER_TABLE_DEBUG(X)                                             \
  X(SAFEFETCH_WHILE_PROTECTED, "safefetch_while_protected")                   \
  X(SAFECOPY_WHILE_PROTECTED, "safecopy_while_protected")                     \
  X(SAFECSTRING_WHILE_PROTECTED, "safecstring_while_protected")               \
  X(SAFESTORE_WHILE_PROTECTED, "safestore_while_protected")                   \
  X(WALL_STOP_WHILE_NOT_ACTIVATED, "wall_stop_while_not_activated")
#else
#define DD_COUNTER_TABLE_DEBUG(X)
#endif

#define X_ENUM(a, b) a,
typedef enum CounterId : int {
  DD_COUNTER_TABLE(X_ENUM) DD_NUM_COUNTERS
} CounterId;
#undef X_ENUM

class Counters {
private:
  static const u32 ALIGNMENT = 16;
  volatile long long *_counters;
  static long long *init();
  Counters() : _counters() {
#ifdef COUNTERS
    _counters = Counters::init();
#endif // COUNTERS
  }

public:
  static Counters &instance() {
    static Counters instance;
    return instance;
  }

  Counters(Counters const &) = delete;
  void operator=(Counters const &) = delete;

  static constexpr int address(int index) { return index * ALIGNMENT; }

  static constexpr int size() {
    return address(DD_NUM_COUNTERS * sizeof(long long));
  }

  static long long *getCounters() {
#ifdef COUNTERS
    return const_cast<long long *>(Counters::instance()._counters);
#else
    return nullptr;
#endif // COUNTERS
  }

  static long long getCounter(CounterId counter, int offset = 0) {
#ifdef COUNTERS
    return Counters::instance()
        ._counters[address(static_cast<int>(counter) + offset)];
#else
    return 0;
#endif // COUNTERS
  }

  static void set(CounterId counter, long long value, int offset = 0) {
#ifdef COUNTERS
    storeRelease(Counters::instance()
                     ._counters[address(static_cast<int>(counter) + offset)],
                 value);
#endif // COUNTERS
  }

  static void increment(CounterId counter, long long delta = 1,
                        int offset = 0) {
#ifdef COUNTERS
    atomicIncRelaxed(Counters::instance()
                         ._counters[address(static_cast<int>(counter) + offset)],
                     delta);
#endif // COUNTERS
  }

  static void decrement(CounterId counter, long long delta = 1,
                        int offset = 0) {
#ifdef COUNTERS
    increment(counter, -delta, offset);
#endif // COUNTERS
  }

  static std::vector<const char *> describeCounters() {
#ifdef COUNTERS
#define X_NAME(a, b) b,
    return {DD_COUNTER_TABLE(X_NAME)};
#undef X_NAME
#else
    return {};
#endif // COUNTERS
  }

  static void reset() {
#ifdef COUNTERS
    memset((void *)Counters::instance()._counters, 0, size());
#endif // COUNTERS
  }
};

#endif // JAVA_PROFILER_LIBRARY_COUNTERS_H
