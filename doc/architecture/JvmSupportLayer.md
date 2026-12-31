<!-- Copyright 2026, Datadog, Inc. -->

# JVM Support Layer

## Scope

The profiler runs on three JVM implementations: HotSpot, OpenJ9 (J9), and
Zing. Code that depends on one implementation lives in a subdirectory of
`ddprof-lib/src/main/cpp`:

| Directory | Implementation | Entry class |
|---|---|---|
| `hotspot/` | HotSpot (OpenJDK, Oracle, GraalVM, DCEVM) | `HotspotSupport` (`hotspot/hotspotSupport.{h,cpp}`) |
| `j9/` | OpenJ9 / IBM J9 | `J9Support` (`j9/j9Support.{h,cpp}`) |
| `zing/` | Azul Zing | `ZingSupport` (`zing/zingSupport.{h,cpp}`) |

Shared code must stay independent of the JVM implementation. When it needs
implementation-specific behavior, it calls one of the abstraction files
(`ddprof-lib/src/main/cpp/AGENTS.md`, "JVM abstraction"):

- `jvmSupport.h`, `jvmSupport.inline.h`, `jvmSupport.cpp`: the `JVMSupport` facade
- `jvmThread.h`, `jvmThread.cpp`: the `JVMThread` native-thread facade
- `vmEntry.h`, `vmEntry.cpp`: the `VM` class, VM detection, and the JVMTI/JNI entry points
- `javaApi.cpp`: the JNI methods behind `com.datadoghq.profiler.JavaProfiler`

These files are the boundary. They may include `hotspot/`, `j9/`, and `zing/`
headers, and they dispatch on the detected VM. Other shared code should call
`JVMSupport::*`, `JVMThread::*`, or `VM::*` instead. The current exceptions are
listed under [Known boundary exceptions](#known-boundary-exceptions).

The build compiles all three implementations on every platform. The native
plugin collects `**/*.cpp` recursively under `src/main/cpp`
(`build-logic/conventions/src/main/kotlin/com/datadoghq/native/NativeBuildPlugin.kt:108`).
The implementation is chosen at run time, not at compile time. Only the
architecture-specific HotSpot files are guarded by the preprocessor, so each
compiles only on its own architecture: `hotspot/hotspotStackFrame_x64.cpp:7`
(`#ifdef __x86_64__`), `hotspot/hotspotStackFrame_aarch64.cpp:7`, and
`hotspot/stubUnwindInfo.cpp:6` (`#ifdef __aarch64__`).

## Implementation selection at load time

The VM type is detected once, in `VM::initShared()` (`vmEntry.cpp:229`). Every
load path goes through this function:

| Load path | Entry point | Calls |
|---|---|---|
| `-agentpath` at JVM start | `Agent_OnLoad` (`vmEntry.cpp:737`) | `VM::initProfilerBridge(vm, false)` (`vmEntry.cpp:747`) |
| `System.loadLibrary` | `JNI_OnLoad` (`vmEntry.cpp:755`) | `VM::initLibrary(vm)` → `initShared()` + `ready()` (`vmEntry.cpp:389-396`) |
| `JavaProfiler.init0()` | `javaApi.cpp:71` | `VM::initProfilerBridge(nullptr, true)` (`javaApi.cpp:80`) |

`initShared()` returns early once `_jvmti` is set, so the detection runs only once.

Detection steps:

1. **`java.vm.name`** (`vmEntry.cpp:250-257`). The VM is HotSpot if the name
   contains `OpenJDK`, `HotSpot`, `GraalVM`, or `Dynamic Code Evolution`. If the
   VM is not HotSpot, a name containing `Zing` sets `_zing`, and a name
   containing `OpenJ9` sets `_openj9`. The name `Zero` is recorded separately as
   `is_zero_vm`, and only affects code marking.
2. **J9 confirmation** (`vmEntry.cpp:270-271`). `_openj9` is overwritten with
   `!_hotspot && J9Support::initialize(...)`. This call looks for the
   `com.ibm.*` JVMTI extension functions. It returns true only if
   `GetOSThreadID`, `GetStackTraceExtended`, and `GetAllStackTracesExtended` are
   all present (`j9/j9Support.cpp:34-58`). So any non-HotSpot VM that exposes
   these extensions is treated as J9, whatever its `java.vm.name` says.
3. **JVM library** (`vmEntry.cpp:219-221`). On J9 the library is
   `libj9vm`. On other VMs it is the library that contains `AsyncGetCallTrace`.
4. **Code marking** (`vmEntry.cpp:360-384`). Each VM gets its own
   name-based classifiers, which mark frames as interpreter, VM runtime, or
   compiler entry:
   - J9 marks code in `libj9vm`, `libj9jit`, `libj9gc`, and `libj9jvmti`.
   - Zing marks its runtime entries.
   - Zero marks its interpreter.
   - All other VMs mark their compiler entries.

The result is available through `VM::isHotspot()`, `VM::isOpenJ9()`, and
`VM::isZing()` (`vmEntry.h:216-221`). The abstraction files branch on these
predicates. More detection-dependent setup:

- `VM::ready()` initializes `VMStructs` only on HotSpot (`vmEntry.cpp:605-612`).
  It can be called more than once. A static flag ensures that the signal
  handlers are installed only once.
- JVMTI event enabling is split. `VM::initProfilerBridge()` enables only
  `VM_DEATH` and `NATIVE_METHOD_BIND` (a native binds once and bindings cannot be
  replayed, so `getMemoryUsage0`'s binding must be seen from agent load). The
  metadata events (`CLASS_LOAD`, `CLASS_PREPARE`, `DYNAMIC_CODE_GENERATED`, and
  `COMPILED_METHOD_LOAD` when CodeHeap is unavailable) are enabled on the first
  `start()` by `Profiler::enablePersistentJvmtiEvents()`, before
  `JVMSupport::initExecution()` snapshots the loaded classes, and stay enabled
  for the life of the process. It replays the code generated before then with
  `GenerateEvents()` in every load mode, not just attach. Because the replay cannot
  add debug info to code compiled before then, `initProfilerBridge()` sets the
  `DebugNonSafepoints` flag itself at agent load on every HotSpot, rather than relying
  on `COMPILED_METHOD_LOAD` to turn it on.
- `can_retransform_any_class` is disabled on J9 (`vmEntry.cpp:502`).
- The JFR `RequestStackTrace` extension is probed only on HotSpot (`vmEntry.cpp:519-521`).
- On Zing, `GC_TRACES | LAST_JAVA_PC` is forced into `_safe_mode` (`Profiler::start()`).

`JVMSupport::initialize()` (`jvmSupport.cpp:32-57`) runs after detection, from
`Profiler::start()`/`Profiler::init()`.
It calls `JVMThread::initialize()`, then checks the `ProfiledThread` TLS key.
If either step fails, profiling is disabled.

## `jvmSupport.h` / `jvmSupport.inline.h`: the `JVMSupport` facade

`JVMSupport` has only static members. It declares `HotspotSupport` as a friend
(`jvmSupport.h:35`), so HotSpot code can read its private jmethodID load state.

| Function | HotSpot | J9 / Zing |
|---|---|---|
| `initialize()` | shared (`JVMThread` + `ProfiledThread` TLS) | shared |
| `initExecution(args, jvmti, jni)` | selects `Fully_loaded`, `Partial_loaded`, or `Lazy_loaded` via `HotspotSupport::shouldPreloadJmethodIDs` / `canResolveLazily` / `initLazyResolution` (`jvmSupport.cpp:79-94`) | always `Fully_loaded`. `fjmethodid=lazy` only logs a warning (`jvmSupport.cpp:95-97`) |
| `walkJavaStack(request)` | `HotspotSupport::walkJavaStack` | ASGCT through `asyncGetCallTrace()`. Debug builds assert that the event is CPU, wall, native malloc, or native socket (`jvmSupport.cpp:112-117`) |
| `walkCurrentJavaStack(request)` | anchor-seeded `walkVM`; returns 0 for failed or unsafe allocation stacks | returns 0 for JVMTI retry |
| `canUnwind(frame, pc)` (inline) | `HotspotStackFrame::unwindAtomicStub` | `false` |
| `isJitCode(pc)` (inline) | `JitCodeCache::isJitCode` | `false` |
| `runtimeStubsMemoryUsage()` (inline) | `JitCodeCache::runtimeStubsMemoryUsage` | `0` |
| `loadAllMethodIDsIfNeeded` / `loadMethodIDsIfNeeded` | `HotspotSupport::loadMethodIDsIfNeededImpl` or `registerClass` (lazy) | `loadMethodIDsImpl`: `GetClassMethods` on every class (`jvmSupport.cpp:229-247`) |
| `enterRedefinitionCall` / `exitRedefinitionCall` / `beforeClassRedefinition` / `afterClassRedefinition` | forwarded to `HotspotSupport` | no-op, except that `afterClassRedefinition` reloads the class's jmethodIDs after a successful redefinition |
| `beginDump` / `endDump` | forwarded to `HotspotSupport` | no-op |
| `resolve(method, bci, result)` (inline) | `HotspotSupport::resolve` (raw `Method*` frames) | `assert(false)` and returns `false`. Raw frames come only from HotSpot `walkVM` |
| `maxHeapBytes()` | `Runtime.maxMemory()` through JNI, resolved once in `initExecution()`. `-1` until resolved | same |
| `isHidden(modifiers)` (inline) | shared modifier-mask test (preload heuristic) | shared |
| `tryIsHiddenClass(jni, cls, out)` | `HotspotSupport::tryIsHiddenClass` (VMStructs on JDK 11–23) | `false` |
| `isHiddenClassName(name, len)` | shared name-based hidden/anonymous class fallback | shared |

`jvmSupport.inline.h` includes `hotspot/hotspotSupport.h` directly
(`jvmSupport.inline.h:9`). Any file that includes the inline header therefore
gets HotSpot declarations, but it should still call only `JVMSupport::*`.

Callers in shared code:

- Stack walking calls `walkJavaStack` (`Profiler::recordSample()`).
- `stackWalker.cpp:80-82` and `perfEvents_linux.cpp` call `isJitCode` and
  `canUnwind`. Both are signal-handler paths, and on non-HotSpot VMs they
  reduce to constant returns.
- The JFR writer calls `resolve`, `beginDump`, and `endDump`
  (`flightRecorder.cpp:764`, `flightRecorder.cpp:1035-1037`).
- The class hooks in `vmEntry.cpp` call the load and redefinition functions:
  `ClassPrepare` at `vmEntry.cpp:641-645`, and the
  `RedefineClasses`/`RetransformClasses` hooks at `vmEntry.cpp:687-731`.

`jniHelper.h` calls `IsVirtualThread` through JNI slot 234 on JDK 21+,
independently of the headers used to build the library. `vmEntry.h` defines the
`JMETHODID_NOT_WALKABLE` frame sentinel; allocation capture retries with JVMTI
rather than retaining unresolved Java frames.

## `jvmThread.h` / `jvmThread.cpp`: the `JVMThread` facade

`JVMThread` keeps a pointer to the VM's own thread structure for the current
thread in a `ThreadLocal`. It also keeps the `java.lang.Thread.tid` field ID.

- `initialize()` (`jvmThread.cpp:16-30`) resolves the current thread through
  `currentThreadSlow()` (`jvmThread.cpp:36-57`):
  - J9: `J9Support::j9thread_self()`
  - Zing: `ZingSupport::initialize(thread)`, which reads `Thread.eetop`
    (`zing/zingSupport.cpp:21-27`)
  - HotSpot: `VMThread::initialize(thread)`, which also reads `eetop` and
    calibrates `VMThread` offsets (`hotspot/vmStructs.cpp:650-670`)
- `current()` / `key()` give access to the cached pointer and its pthread key.
  `perfEvents_linux.cpp:177` compares this key with its own.
- `nativeThreadId(jni, thread)` (`jvmThread.cpp:32-34`) calls
  `J9Support::GetOSThreadID` on J9. On all other VMs it calls
  `VMThread::nativeThreadId` first; when that returns -1 — on Zing, whose
  VMStructs discovery finds no JavaThread `_osthread` field — it falls back
  to `Profiler::nativeThreadForJavaId(javaThreadId)`, which resolves the
  native tid from the java-tid → native-tid map that each thread's own
  `ThreadStart` callback populated (`ThreadInfo::registerJavaToNative`,
  `_java_to_native`). Threads that were already alive when the profiler
  started never received a `ThreadStart` callback and resolve -1 on Zing:
  their samples carry no `javaName`, and queue-time attribution and the
  `javaApi` origin tid skip them. The map outlives `clearAll(live)` and
  `clearAll()` (a reset start does not restart the JVM); entries of threads
  that died while the profiler was stopped are reaped at resume by
  `Profiler::reapJavaToNativeAgainstLiveThreads()`, reconciling on the java
  identity so a recycled native tid cannot resurrect a mapping.
- `javaThreadId()` reads `Thread.tid`. `hasJavaThreadId()` reports whether that
  field was found.

## What each implementation directory provides

### `hotspot/`

This is the largest implementation. It is the only one with its own stack
walker, with raw `Method*` frames, and with lazy jmethodID resolution.

| File | Role |
|---|---|
| `hotspotSupport.{h,cpp}` | `HotspotSupport`: `walkJavaStack`/`walkVM`, ASGCT with fault recovery (`withUcontextFaultRecovery`), jmethodID preload policy, `fjmethodid=lazy` (`registerClass`, `resolve`, redefinition tracking, dump-time class pinning). `JVMSupport` is a friend (`hotspotSupport.h:131`), and the walker internals are private |
| `contEntryTable.{h,cpp}` | `ContEntryTable`: the per-PC `enterSpecial` layout, decoded once per JVM by the first walker that reaches the wrapper |
| `hotspotStackFrame.h`, `hotspotStackFrame_{x64,aarch64}.cpp` | `HotspotStackFrame`: unwinds through compiled frames, stubs, prologues, epilogues and sampled continuation-entry phases, and saves and restores the `JavaFrameAnchor` on fault recovery |
| `vmStructs.{h,inline.h,cpp}` | Reads `gHotSpotVMStructs` offsets, and defines `VMThread`, `VMMethod`, `VMFlag`, `CodeHeap`, and related types |
| `frozenStackWalker.{h,cpp}` | `FrozenStackWalker`: restores frozen Java callers from supported HotSpot heap stack chunks at verified continuation return barriers; see [FrozenStackWalker](FrozenStackWalker.md) |
| `jitCodeCache.{h,cpp}` | JIT and runtime-stub address ranges from `CompiledMethodLoad`/`DynamicCodeGenerated`, used by `isJitCode` and `runtimeStubsMemoryUsage` |
| `stubUnwindInfo.{h,cpp}` | Per-PC unwind phases for HotSpot runtime stubs (aarch64 only). They are computed in the `DynamicCodeGenerated` callback, and the walker reads them without locks |
| `klassRegistry.{h,cpp}` | Redefinition marks keyed by `Klass*` for `fjmethodid=lazy` (`HotspotSupport::_klass_registry`, `hotspotSupport.h:161`) |
| `klassTraceId.{h,cpp}` | Finds `Klass::_trace_id` by probing, so a stale raw frame can be told apart from a class that reused the same `Klass*` |

Native DWARF steps are shared by `StackWalker::walkDwarf` and the VM walker
through `dwarfStep.inline.h`. An FDE starts from the CFA, FP and return-address
rules of its CIE's initial instructions, tracking the CIE's declared
return-address column. A non-ABI return-address column (such as arm64 column 32
in a signal-frame CIE) starts untracked until an offset rule locates it, so a
separate `x30` save cannot override the interrupted PC. When an ABI CIE sets no
return-address rule, the return address is in LR on arm64, and PLT leaf
descriptors use the same rule. Compact and
extended `DW_CFA_restore` for FP or the return address restore the CIE-defined
rule, including a non-default stack offset;
`DW_CFA_same_value` also keeps the return address in LR, as does a
`DW_CFA_val_expression` of exactly `DW_OP_breg30 0` in its canonical encoding.
An unsupported return-address rule ends the walk and marks the trace truncated
instead of reusing an older rule. An explicitly undefined return address marks
an outermost frame and does not set truncation.
A saved return-address slot applies only while its CFI offset rule is active. On x64 the initial
return address remains at CFA-8. LR is read only where the registers describe the
current PC: the sampled leaf, or a context restored at a signal frame. Recovered
PCs retain the normal return-address attribution and PAC stripping.

For arm64 compiled callers, `StackFrame::adjustSP()` also accounts for temporary
16-byte argument or register-save areas outside the nmethod's fixed frame.
C1 subtype checks and VM-leaf calls are recognized at their pending stack pop,
with a matching push before the call. A bounded scan allows far-call address
setup between the push and call; it stops at the method entry and rejects
unrelated instructions and fixed FP/LR saves. Continuation-entry spills use
their separate entry-phase decoder before ordinary compiled-frame dispatch.
C1 object-arraycopy has a second live save area around its subtype-check call.
Matching pair pops on both paths of the following result branch establish the
additional 16 bytes; the branch-target window is bounded to 1,024 bytes, and
the remaining 16-byte outer save is also recognized when interrupted at the
result branch or at either branch's pending pop.

Interrupted arm64 JNI wrappers use their generated register-save phases rather
than the complete frame size. Before the local-storage subtraction, only the
saved FP/LR pair is popped. The bounded normal tail decoder requires
`mov sp, fp; ldp fp, lr, [sp], #16`, optional LR authentication, the thread's
pending-exception load, its conditional branch and `ret`. At the pending `ldp`
it restores the two live stack words; later phases use the interrupted LR and
never read the saved pair below the restored SP. The epilogue repair applies to
exact interrupted PCs, while recovered return addresses keep the normal
compiled-frame path.

Current Linux arm64 kernels ship no DWARF metadata for the vDSO's
`__kernel_rt_sigreturn`. A kernel that marks it as a signal frame takes the CFI
path instead. `SignalFrame::decode` in `signalFrame_linux.cpp` recognizes its
instruction pair and validates the `siginfo_t`/`ucontext_t` layout before
returning saved registers.

The shared native step applies recovered PC, SP, FP and register-context provenance;
unsupported ABIs return `NOT_SIGNAL` without probing code or stack memory.

The interrupted PC is exact; its LR can seed the next leaf after native handler
frames were recorded. The VM walker also recognizes interrupted Java entry,
interpreter, epilogue and vtable phases after that prefix.

Invalid instructions or saved registers reject recovery without modifying either
ucontext. Restoration requires an aligned interrupted SP within the walk's stack
bound, above the whole `siginfo_t` and `ucontext_t`.
Recognized restorers whose saved context is invalid remain marked truncated.
Linux also permits custom restorers through `SA_RESTORER`
(`arch/arm64/kernel/signal.c`, `setup_return`). Outside the vDSO, the walker
decodes only at the restorer the kernel reports for a three-argument handler that
`OS::installSignalHandler` installed. It reads the restorer back with
`rt_sigaction` right after the install, if the kernel still holds that handler,
and passes it to `SignalFrame::trustRestorer`; the trust then persists. musl
always installs its own `__restore_rt`. On musl arm64, once the CPU or
wall-clock engine has installed its handler, walks across a nested handler
continue through that restorer. `OS::replaceCrashHandler` does not set it.
A row explicitly marked as a signal frame follows its CFI instead. Other syscall
numbers do not activate this fallback.
`decode` reads code only in the vDSO and at the trusted restorer. Elsewhere it
compares the pc with the trusted restorer before any read, because reading code
at every native pc would cost a cache miss per frame. Any other restorer keeps
its CFI or the FP-chain walk. Without signal CFI, the FP-chain walk continues
from the interrupted LR in the kernel's frame record instead of the exact pc,
so frames at that boundary can be missing or misattributed.

The walker does not run the `enterSpecial` decoders below on each sample.
`ContEntryTable` runs them once, at every instruction offset of the wrapper, and
publishes the result with release/acquire. The first walker that reaches the
wrapper builds it; until it is published, and after an interrupted build, lookups
decode the code at the PC directly. Each lookup that finds the table being built
increments `walkvm_cont_entry_table_pending`. The build reads the nmethod fields once, so the
decoders make no VMStructs reads per offset. On x64 it also locates the normal
epilogue once.
The table covers the first 1024 code bytes. An unrecognized
prologue at the verified entry, or a longer wrapper, increments
`walkvm_cont_entry_layout_unknown` once.

On x64 with `-XX:+CheckJNICalls`, the cleanup of JDK 24 and 25 pushes RAX and calls
into the VM. The decoder cannot place SP there, so every complete-frame PC is unknown
on such a JVM. Phase recovery then applies only to the prologue. The arm64 cleanup
keeps the value in a callee-saved register, and its VM call uses the recognized spill.

Directly sampled `enterSpecial` frames use
`HotspotStackFrame::continuationEntryFrameWords()` to locate the carrier SP.
The helper distinguishes the prologue's register save and storage allocation,
the complete frame, and the normal epilogue's storage deallocation and register
restore. The walker checks bounds and alignment before reading saved FP/PC;
before the save and after the restore it uses the sampled FP and LR (aarch64)
or return-PC stack slot (x64). Unknown prologues fail rather than applying the
complete-frame size. Pointer-authentication instructions are recognized on
arm64, and recovered PCs have PAC bits stripped.

On x64, `continuationEntryExceptionLayout()` decodes the generated exception
section separately from the scalar normal-frame helper. A bounded scan identifies
the normal epilogue, then validates the exception cleanup, resolver arguments,
stack-alignment branches, calls and final `pop rax; pop rdx; jmp rbx` sequence.
The layout distinguishes saved RBP from restored RBP: after `push rax`, the old
saved-RBP slot contains an exception object, not a frame pointer. The carrier PC
is the last live stack word until `pop rdx`; a direct sample at the final jump
uses interrupted RDX instead. Both near calls and full-address RAX calls are
recognized, including HotSpot's byte-test optimization for stack alignment.

A native unwind returning to a recognized x64 resolver call uses its reconstructed
SP and RBP and the still-stacked carrier PC. Only actual call-return instruction
boundaries qualify; an older PC after `pop rdx` must not borrow interrupted RDX.
Recovery does not follow `JavaThread::_cont_entry`, which can already name a
parent, or advance the nested-entry cursor to the retiring spill. Unknown code,
invalid branch targets, non-instruction PCs and out-of-blob reads fail with
truthful error/truncation. Carrier SP alignment/bounds and FP/PC admission checks
remain shared with normal recovery.

Interpreter-only execution uses a separate entry before the verified compiled
entry on both architectures. The decoder locates that entry's recognized frame
setup with a bounded scan before the compiled entry. Its prologue and established
frame then use their own setup rather than the later compiled frame-complete
offset. Unknown setup sequences fail conservatively.

On arm64 the exception epilogue finishes with `mov x3, lr; br x1` after
`leave()` has restored SP and FP/LR. A sample at either instruction uses the
restored FP and LR, including when `leave()` authenticates LR. The decoder
requires both instructions and bounds the forward read to the same code blob.
An isolated move or branch does not select this recovery path.

During arm64 exception-handler resolution, `call_VM_leaf_base()` temporarily
spills `x8` and `x12`. The decoder recognizes the bounded spill, target-load,
call and restore sequence and adds two words while the spill is live. The
ordinary entry-frame size applies before the spill and after its restoration.
A spill followed by an unknown sequence makes the layout unknown, because the
spill has already moved SP. The walker then stops with `break_cont_entry_fp`.
This adjustment reads code only and also applies when native unwinding recovers
a return PC into the spilled entry. It does not use sampled register values at
that recovered PC.

Normal prologue/epilogue phase recovery applies only to the exact sampled PC.
Apart from recognized VM-leaf resolver layouts, recovered return addresses keep
the existing continuation-entry metadata and stack-argument recovery. On x64, a
return to the exact entry return PC skips the phase decoders because its entry is
still published. Another return the decoders reject uses the exported chain only
when the next entry starts at SP, where `enterSpecial` publishes it. On both
architectures, any PC inside `enterSpecial` follows the exported chain only when
the entry it names starts at SP; after cleanup unlinks the entry, the chain names
the parent. During
entry publication and removal, `JavaThread::_cont_entry` can name the enclosing
entry; a sampled entry only advances the nested-entry cursor when the published
entry matches its own saved-register slots. The carrier validation and
continuation truncation policy are shared by both recovery paths.

On HotSpot JDK 21+, initialization recognizes the return-barrier prefix that
loads `JavaThread::_cont_entry` into SP: `ldr x8, [x28, #offset]; mov sp, x8`
on arm64, or `mov rsp, [r15 + offset]` on x64. It copies a bounded eight bytes,
checks the instruction shape and the field's alignment and bounds within the
exported `JavaThread` size, then publishes the inferred offset with release
semantics. Bounds use `JavaThread` independently of the smaller `Thread` base
type used by `VMThread` casts. Walkers acquire-load the offset. Unknown prefixes leave the capability
unavailable. This inferred offset stays separate from the continuation fields
that some JVMs export and does not change anchor redirection or nested-entry handling.

Sampled return barriers, including those reached through native signal trampolines,
may lack Java stack-argument metadata. Without exported entries, they read the current
entry through the inferred thread offset.

The `enterSpecial` nmethod's validated frame size locates its saved FP/PC pair.
Stack range, alignment and carrier admission checks apply before proceeding.
Frozen boundaries remain marked truncated even when carrier recovery succeeds.

Positive ConstMethod argument counts do not determine an OSR frame's extension.
Such OSR frames mark the count unknown (`-1`) and use validated thread-entry recovery
for both nonzero and zero-extension layouts, rather than guessing padding.

Ordinary invocation counts and zero-argument frames retain SP-based recovery.
Missing or invalid inferred metadata rejects unknown-count recovery.

A consumed top entry below the current SP cannot be reused at a later nested crossing.
Exported entries retain parent-cursor traversal.

Recognized arm64 VM-leaf spills also recover an entry that exception cleanup has
already unlinked from the thread. Exported layouts must agree with the entry FP
derived from the nmethod size. The nested-entry cursor records that physical entry
so the next crossing follows its parent once.

Native thaw calls return inside the barrier stub, where SP has already changed.
The runtime-stub lookup identifies these PCs by matching the registered stub's
start to the known return-barrier entry. They use the current thread's entry
metadata, independently of any earlier Java frame's stack-argument count.
At a verified frozen boundary, the walker first attempts to restore heap-resident
Java callers with `FrozenStackWalker`. A complete recovery removes only the
truncation introduced by that boundary; an earlier truncation remains set.
Unsupported states, layouts and collectors retain the truncation fallback.
Missing carrier-entry metadata still rejects carrier recovery independently of
whether the frozen Java callers were restored.
A remount's `cont_thaw` stub recovers the carrier the same way, without heap
recovery. On x64 it pops its return PC before calling into the VM, so its
interior PCs cannot be unwound to `enterSpecial`.
The walker finds the stub's start through the `StubRoutines::_cont_thaw` symbol.

Every continuation crossing retires both the live Java frame anchor and its saved
recovery SP. The post-loop anchor fallback must not append frames from the consumed
continuation again, whether the walk stops at the synthetic root or continues onto
the carrier.

Caveats:

- **Architecture-specific unwinding.** `unwindAtomicStub` always returns
  `false` on x86_64 (`hotspot/hotspotStackFrame_x64.cpp`). On aarch64 it
  unwinds through generated `Stub*` code when the link register points into
  libjvm (`hotspot/hotspotStackFrame_aarch64.cpp`). The unwind helpers
  return the raw return address on every architecture. When the result is
  written back into the ucontext for an ASGCT retry,
  `stepIntoCallForAsgct()` subtracts one only on x86_64
  (`hotspot/hotspotStackFrame.h`).
- **Stub unwind tables.** `StubUnwindInfo` exists only on aarch64. On x64,
  `unwindStub()` ignores the `info` argument (`hotspot/hotspotStackFrame.h`,
  comment on `unwindStub`). The analyzer checks whether incoming branches agree on
  the stack state at a target. It marks unsupported ranges so `unwindStub()` can
  fall back to name-based heuristics. Code after an indirect branch normally falls
  back; `multi_entry` blobs can contain separately analyzed entries.
- **`klassRegistry` is not signal-safe.** Every operation takes an internal
  mutex and calls JNI (`hotspot/klassRegistry.h`, class comment). It is used
  from the redefinition hooks and at dump time, never from a signal handler.
- **Lazy mode depends on `KlassTraceId`.** If calibration finds no offset
  (for example, a build without JFR), `initLazyResolution()` fails, and
  `initExecution()` falls back to `Partial_loaded` (`jvmSupport.cpp:86-91`).
- **Checked JNI needs a verified mirror read.** `VMKlass::fromJavaClass_or_null()`
  reads the class mirror from the JNI handle without a JNI call. Under
  `-Xcheck:jni`, it reads only after `VM::ready()` has checked raw reads of the
  `java.lang.Object` and `java.lang.String` mirrors against their class names.
  If that check fails, calibration fails and lazy mode falls back as above.
  The check needs the live phase. With `-agentpath`, classes prepared before
  `VMInit` get no mirror read, so JDK 8 skips their class-loader-data patch.
- **VMStructs accessors state their protection.** An accessor that reads VM
  memory that can fault takes `template <MemoryAccess access>`, with no default.
  `<SAFE_ACCESS>` reads through `SafeAccess` and returns a fallback on a fault.
  `<DIRECT_ACCESS>` is a
  plain load for callers inside a `sigsetjmp` window: `walkVM`,
  `getJavaTraceAsync`, `walkCurrentJavaStack` and `protectedWalk`. There, a
  fault ends the walk at that frame. In `walkVM`, a partly mapped `VMThread`
  faults on its first read, so the sample loses its native frames.
  `STACKWALK_LONGJMP_RECOVERED` counts it together with all other recovered faults.
  Debug builds assert an active window on
  `<DIRECT_ACCESS>`. The vtable receiver capture keeps SafeAccess, so that a fault
  drops only the receiver frame (see below). So does the nmethod range check in
  the CodeHeap probe for that capture before the ASGCT retry in
  `getJavaTraceAsync`, so that an unreadable nmethod skips the receiver instead
  of losing the retry. So does
  `VMThread::isThreadAccessible()` in `getJavaTraceAsync`: it gates `VM::jni()`,
  whose GetEnv runs in libjvm, where a fault is not recovered.
- **`cstack=vm` needs `VMStructs`.** If `VMStructs::hasStackStructs()` is false,
  `cstack=vm` is downgraded to DWARF or `no` (`Profiler::start()`).

#### Continuation completeness

HotSpot can leave older virtual-thread callers frozen in heap `StackChunk` objects
after a partial thaw. `walkVM` classifies continuation boundaries with `ContBoundary`:
a verified thawed boundary proves no callers remain frozen. That proof does not hold
when the walk crossed freeze/thaw runtime frames first: the transition was in
progress, so the trace stays truncated at every boundary kind. A verified return
barrier first marks the trace truncated, then attempts bounded heap-caller
recovery where the sampled state, collector and layout permit it. Complete heap
recovery removes only this boundary's new truncation; unavailable or incomplete
recovery and unverified crossings retain it. Reaching a carrier alone does not
establish completeness.

With `cstack=vm`, each crossing ends the walk, with a `JVM Continuation` root when
the buffer has room. With
`cstack=vmx`, the walk continues on the carrier; a crossing it cannot complete
emits an error frame, so the sample is marked truncated. Without exported
`ContinuationEntry` metadata, known boundaries derive the entry from SP, the
stack-argument count and `enterSpecial`'s frame size. Frozen boundaries may use
the thread's entry, and only unknown thawed or unverified boundaries guess it
from FP.

`Recording::writeStackTraceHeader` preserves the walker flag even when the final
Java frame is an entry method such as `Thread.run`. A verified thawed crossing also
preserves truncation established earlier in the walk.

The blocking wall-clock oracle requires positive carrier visibility and exact
blocking-workload lambda samples. Every selected sample must retain carrier ancestry
or report truncation.

`FrozenVirtualThreadStackTest` separately compares logical callers and verifies truthful
completeness reporting. Deterministic oracle tests reject mixed good/bad and CPU-only data.

### HotSpot vtable receiver frames

VM walking and ASGCT stub recovery can emit `<vtable_receiver>` immediately before the leaf vtable stub.
This requires `vtable_target` and class-name VMStructs; `cstack=no` omits both frames.
The `cpu` option enables the feature; `event=cpu` and implicit CPU defaults do not.

Capture runs inside the walker's crash-protection scope, before unwinding.
`VMKlass::fromOop` reads the receiver header with `SafeAccess` and validates the decoded klass.
An unreadable receiver drops only the receiver frame.
PC/SP/FP must match the interrupted leaf to prevent redirected callers from using stale arguments.

Capture reserves space for the stub and, with ASGCT, a retry or error frame.
If an ASGCT recovery prefix fills the frame budget, the trace is marked truncated.

Receiver frames store a raw `VMSymbol*`, not a `jmethodID`.
Dump-time resolution reads the symbol with `SafeAccess` to assign the declaring class.

The capture also records what the signal handler could learn about the
receiver's hidden status in the frame's `bci` (`BCI_VTABLE_RECEIVER_HIDDEN`,
`BCI_VTABLE_RECEIVER_ORDINARY`, or unknown via `BCI_VTABLE_RECEIVER`): on
HotSpot JDK 15–23 the `Klass::_access_flags` hidden bit is authoritative;
JDK 11–14 reads the anonymous bit instead — a readable clear bit is
authoritative ORDINARY, a set bit drops the receiver, and only an unreadable
bit leaves the state unknown. JDK 24+ and unreadable hidden flags (and
JDK 15–16 with an unreadable anonymous bit)
leave the state unknown and the dump
falls back to the name heuristic for `Method.hidden`. The `+0x` → `.0x` name
normalization runs only for the authoritative hidden state, and for unknown
receivers on JDK 24+ where the name shape is the only signal (matching
`readMethod` and the JVMTI class pass, so hidden receivers join their class
records; a legal ordinary `+0x` name there is renamed too — the accepted
trade-off). Ordinary and 15–23-unknown receivers keep their raw names. JDK
11–16 VM-anonymous receivers are dropped entirely: their per-class identity
needs a JVMTI call the signal handler must not make, and the raw
`Klass::_name` would mislabel ordinary classes. A hidden and an ordinary
receiver that resolve to the same class entry (the unresolved sentinel) get
separate method rows via a hidden bit in the `MethodMap` receiver key.

### `j9/`

| File | Role |
|---|---|
| `j9Support.{h,cpp}` | `J9Support`: resolves the `com.ibm.*` JVMTI extensions, `j9thread_self`, `GetOSThreadID`, `GetStackTraceExtended`/`GetAllStackTracesExtended`, the frame-type mapping (`sanitizeJ9FrameType`), and the sampler policy |
| `j9WallClock.{h,cpp}` | `J9WallClock` engine: a dedicated thread (`"java-profiler Sampler"`) that calls `GetAllStackTracesExtended` on each tick (`j9/j9WallClock.cpp:82-99`) |

Caveats:

- **The ASGCT-or-JVMTI choice is made per engine.** `Profiler::selectCpuEngine`
  and `selectWallEngine` choose `J9WallClock` (the JVMTI path) when any of these
  holds:
  - `J9Support::shouldUseAsgct()` is false. The system property
    `dd.profiling.ddprof.j9.sampler` set to `jvmti` makes it false.
  - `J9Support::can_use_ASGCT()` is false. J9's ASGCT is not
    async-signal-safe before OpenJ9 0.51, so the profiler requires at least
    8u451, 11.0.27, 17.0.15, or 21.0.7. It rejects every other J9 major version.
  - For wall clock only: `wallsampler=jvmti` is set.

  An explicit CPU event (`event=itimer`, `ctimer` or a perf event) without a
  `cpu=` interval skips these checks and uses ASGCT.
- **J9 sampler warnings.** Each selection function reports why it chose, as a
  `SamplerChoice`. Before `_jfr.start()`, `Profiler::start()` passes both
  choices to `J9Support::reportSamplerRisks()`, which prints a
  `[ddprof] [WARN]` line to stderr in two cases:
  - ASGCT is in use and `J9Support::isAsgctDeadlockProneVersion()` is true. On
    OpenJ9 0.60 and IBM SDK 8 SR8 FP70 to FP74, ASGCT can take a JIT monitor
    that the interrupted thread holds, and the JVM deadlocks. The profiler
    keeps ASGCT. The warning recommends an upgrade, or
    `-Ddd.profiling.ddprof.j9.sampler=jvmti`. With an explicit CPU event, the
    property needs a `cpu=` interval or `event=cpu` as well.
  - `can_use_ASGCT()` replaced ASGCT with the JVMTI sampler.

  The recording setting `j9AsgctDeadlockRisk` is true only in the first case.
  It follows the selected engine, so it stays true if that engine then fails to
  start.
- **`J9WallClock` names itself by mode.** In CPU mode `name()` is
  `J9Execution` and it skips threads that are not RUNNABLE. In wall mode it
  calls `sampleIdleThreads()`, `name()` becomes `J9WallClock`, and every thread
  is recorded (`j9/j9WallClock.h:44-50`, `j9/j9WallClock.cpp:110-148`).
  Sampling runs on a normal attached thread, not in a signal handler.
- **jmethodID safety.** Only JDK 8 J9 is considered safe for deferred jmethodID
  resolution (`J9Support::is_jvmti_jmethodid_safe`, `j9/j9Support.h:102-106`).
  On other versions the profiler warns and suggests `-XX:+KeepJNIIDs=true`.
- **Friends.** `J9Support` declares `JVMThread` and `J9WallClock` as friends,
  so they can call the private `GetOSThreadID` (`j9/j9Support.h:75-76`).

### `zing/`

`ZingSupport` has a single function, `initialize(jthread)`. It returns the VM
thread pointer from `Thread.eetop` (`zing/zingSupport.cpp:12-27`). All other Zing
behavior is shared code that branches on `VM::isZing()`:

- Java stacks are collected with ASGCT (`jvmSupport.cpp:112-117`).
- Runtime entries are marked (`vmEntry.cpp:378-379`).
- `_safe_mode` is forced (`Profiler::start()`).

Caveat: `JVMThread::nativeThreadId()` sends Zing to
`VMThread::nativeThreadId()`. That function returns -1 unless
`_has_native_thread_id` is set (`hotspot/vmStructs.inline.h:77-83`). The flag is
set only in `VMThread::initialize()` (`hotspot/vmStructs.cpp:667`), and Zing
never calls that function. CI covers Zing 17 and 21 on Linux glibc amd64 and
aarch64 (`.github/workflows/test_workflow.yml`, `.gitlab/dd-trace-integration/.gitlab-ci.yml`,
and `.gitlab/build-deploy/.gitlab-ci.yml`).

## Known boundary exceptions

In these shared files, outside the abstraction files, `grep -E '#include ["<](hotspot|j9|zing)/'`
finds direct includes of implementation headers:

| File | Includes |
|---|---|
| `profiler.cpp:23-26` | `hotspot/vmStructs.inline.h`, `hotspot/hotspotSupport.h`, `j9/j9Support.h`, `j9/j9WallClock.h` (engine selection, `VMStructs::hasStackStructs`) |
| `flightRecorder.cpp:43` | `hotspot/vmStructs.h` |
| `livenessTracker.cpp:17-18` | `hotspot/vmStructs.h`, `hotspot/vmStructs.inline.h` |
| `sanityCheck.cpp:12-13` | `hotspot/vmStructs.h`, `hotspot/vmStructs.inline.h` |
| `threadState.inline.h:11` | `hotspot/vmStructs.h` |

New code should not add to this list. If shared code needs a new
implementation-specific query, add it to `JVMSupport` (or to `JVMThread`/`VM`).
Add a branch for each VM there, and include a non-HotSpot fallback, as the
inline functions in `jvmSupport.inline.h` do.

## Adding a capability

1. Declare a static function in `jvmSupport.h`. If it is called from a signal
   handler, make it `inline` in `jvmSupport.inline.h`.
2. Branch on `VM::isHotspot()` / `VM::isOpenJ9()` / `VM::isZing()`. Call the
   implementation class and return a safe default for VMs that lack the feature.
3. Put the implementation in `hotspot/`, `j9/`, or `zing/`. If an
   implementation function must stay private, declare `JVMSupport` as a friend
   (a HotSpot-only method that shared code must not call, e.g. `VMThread::nativeThreadId()`,
   is private or asserts `VM::isHotspot()`; shared code calls `JVMThread`/`JVMSupport`),
   as `HotspotSupport` does.
4. Shared callers include `jvmSupport.h` (or `jvmSupport.inline.h`), not the
   implementation header.
