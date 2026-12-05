/*
 * Copyright 2020 Andrei Pangin
 * Copyright 2026, Datadog, Inc.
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

#include "jfrMetadata.h"
#include "counters.h"
#include "vmEntry.h"

std::map<std::string, int> Element::_string_map;
std::vector<std::string> Element::_strings;

JfrMetadata JfrMetadata::_root;
bool JfrMetadata::_initialized = false;
std::vector<NoField *> JfrMetadata::_nofields;

JfrMetadata::JfrMetadata() : Element("root") {}

// Private helper: recursively delete all heap-allocated Elements in the subtree.
// Safe to call only when no profiling engines are running (called from reset()).
static void deleteElementTree(Element *e) {
  if (e == nullptr) return;
  for (const Element *child : e->_children) {
    deleteElementTree(const_cast<Element *>(child));
  }
  delete e;
}

// Must only be called after all profiler engines are stopped and no signal
// handlers can fire. std::vector/std::map are not async-signal-safe.
void JfrMetadata::reset() {
  // Recursively delete all heap-allocated Elements in the tree before clearing vectors.
  for (const Element *child : _root._children) {
    deleteElementTree(const_cast<Element *>(child));
  }
  // Delete all tracked NoField instances that were allocated during initialize()
  for (NoField *nf : _nofields) {
    delete nf;
  }
  _nofields.clear();
  _root._children.clear();
  _root._attributes.clear();
  _strings.clear();
  _string_map.clear();
  // Re-register "root" at ID 0 so _root._name (const 0) stays valid
  getId("root");
  _initialized = false;
}

void JfrMetadata::initialize(
    const std::vector<std::string> &contextAttributes) {
  if (_initialized) {
    return;
  }

  _root
      << (element("metadata")

          << type("boolean", T_BOOLEAN) << type("char", T_CHAR)
          << type("float", T_FLOAT) << type("double", T_DOUBLE)
          << type("byte", T_BYTE) << type("short", T_SHORT)
          << type("int", T_INT) << type("long", T_LONG)

          << type("java.lang.String", T_STRING)

          << (type("java.lang.Class", T_CLASS, "Java Class")
              << field("classLoader", T_CLASS_LOADER, "Class Loader", F_CPOOL)
              << field("name", T_SYMBOL, "Name", F_CPOOL)
              << field("package", T_PACKAGE, "Package", F_CPOOL)
              << field("modifiers", T_INT, "Access Modifiers"))

          << (type("java.lang.Thread", T_THREAD, "Thread")
              << field("osName", T_STRING, "OS Thread Name")
              << field("osThreadId", T_LONG, "OS Thread Id")
              << field("javaName", T_STRING, "Java Thread Name")
              << field("javaThreadId", T_LONG, "Java Thread Id"))

          << (type("jdk.types.ClassLoader", T_CLASS_LOADER, "Java Class Loader")
              << field("type", T_CLASS, "Type", F_CPOOL)
              << field("name", T_SYMBOL, "Name", F_CPOOL))

          << (type("jdk.types.FrameType", T_FRAME_TYPE, "Frame type", true)
              << field("description", T_STRING, "Description"))

          << (type("jdk.types.ThreadState", T_THREAD_STATE, "Java Thread State",
                   true)
              << field("name", T_STRING, "Name"))

          << (type("datadog.types.ExecutionMode", T_EXECUTION_MODE,
                   "Execution Mode", true)
              << field("name", T_STRING, "Name"))

          << (type("jdk.types.StackTrace", T_STACK_TRACE, "Stacktrace")
              << field("truncated", T_BOOLEAN, "Truncated")
              << field("frames", T_STACK_FRAME, "Stack Frames", F_ARRAY))

          << (type("jdk.types.StackFrame", T_STACK_FRAME)
              << field("method", T_METHOD, "Java Method", F_CPOOL)
              << field("lineNumber", T_INT, "Line Number")
              << field("bytecodeIndex", T_INT, "Bytecode Index")
              << field("type", T_FRAME_TYPE, "Frame Type", F_CPOOL))

          << (type("jdk.types.Method", T_METHOD, "Java Method")
              << field("type", T_CLASS, "Type", F_CPOOL)
              << field("name", T_SYMBOL, "Name", F_CPOOL)
              << field("descriptor", T_SYMBOL, "Descriptor", F_CPOOL)
              << field("modifiers", T_INT, "Access Modifiers")
              << field("hidden", T_BOOLEAN, "Hidden"))

          << (type("jdk.types.Package", T_PACKAGE, "Package")
              << field("name", T_SYMBOL, "Name", F_CPOOL))

          << (type("jdk.types.Symbol", T_SYMBOL, "Symbol", true)
              << field("string", T_STRING, "String"))

          << (type("profiler.types.LogLevel", T_LOG_LEVEL, "Log Level", true)
              << field("name", T_STRING, "Name"))

          << (type("profiler.types.AttributeValue", T_ATTRIBUTE_VALUE, "Value",
                   true)
              << field("value", T_STRING, "Value"))

          << (type("profiler.types.CounterName", T_COUNTER_NAME, "Value", true)
              << field("value", T_STRING, "Value"))

          << (type("datadog.ExecutionSample", T_EXECUTION_SAMPLE,
                   "Method CPU Profiling Sample")
                  << category("Datadog", "Profiling")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("eventThread", T_THREAD, "Thread", F_CPOOL)
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("state", T_THREAD_STATE, "Thread State", F_CPOOL)
                  << field("mode", T_EXECUTION_MODE, "Execution Mode", F_CPOOL)
                  << field("weight", T_LONG, "Sample weight")
                  << field("correlationId", T_LONG, "Async Stack Trace Correlation ID")
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID")
                  << field("activeCount", T_INT, "Threads Active on Local Root Span")
                  << field("taskId", T_INT, "Logical Task ID") ||
              contextAttributes)

          << (type("datadog.MethodSample", T_METHOD_SAMPLE,
                   "Method Wall Profiling Sample")
                  << category("Datadog", "Profiling")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("eventThread", T_THREAD, "Thread", F_CPOOL)
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("state", T_THREAD_STATE, "Thread State", F_CPOOL)
                  << field("mode", T_EXECUTION_MODE, "Execution Mode", F_CPOOL)
                  << field("weight", T_LONG, "Sample weight")
                  << field("correlationId", T_LONG, "Async Stack Trace Correlation ID")
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID")
                  << field("activeCount", T_INT, "Threads Active on Local Root Span")
                  << field("taskId", T_INT, "Logical Task ID") ||
              contextAttributes)

          << (type("datadog.WallClockSamplingEpoch", T_WALLCLOCK_SAMPLE_EPOCH,
                   "WallClock Sampling Epoch")
              << category("Datadog", "Profiling")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("duration", T_LONG, "Duration", F_DURATION_MILLIS)
              << field("samplePoolSize", T_INT, "Sample Pool Size")
              << field("numSuccessfulSamples", T_INT,
                       "Number of Successful Samples")
              << field("numFailedSamples", T_INT, "Number of Failed Samples")
              << field("numExitedThreads", T_INT,
                       "Number of Exited Threads Before Handling Signal")
              << field("numPermissionDenied", T_INT,
                       "Number of Permission Denied Errors")
              << field("numSuppressedOwnedBlock", T_LONG,
                       "Signals suppressed for lifecycle-owned blocked intervals during the epoch"))

          << (type("datadog.ObjectSample", T_ALLOC, "Allocation sample")
                  << category("Datadog", "Profiling")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("objectClass", T_CLASS, "Object Class", F_CPOOL)
                  << field("size", T_LONG, "Original Size", F_BYTES)
                  << field("weight", T_FLOAT, "Sample weight")
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID") ||
              contextAttributes)

          << (type("datadog.HeapLiveObject", T_HEAP_LIVE_OBJECT,
                   "Heap Live Object")
                  << category("Datadog", "Profiling")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("objectClass", T_CLASS, "Object Class", F_CPOOL)
                  << field("age", T_LONG, "Age", F_UNSIGNED)
                  << field("size", T_LONG, "Original Size", F_BYTES)
                  << field("weight", T_FLOAT, "Sample weight")
                  << field("leakTag", T_LONG, "Leak Tag", F_UNSIGNED)
                  << field("leakTagIncarnation", T_LONG,
                           "Leak Tag Incarnation", F_UNSIGNED)
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID") ||
              contextAttributes)

          << (type("datadog.ReferenceChain", T_REFERENCE_CHAIN,
                   "Live Object Reference Chain")
              << category("Datadog", "Profiling")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("targetTag", T_LONG, "Frontier Tag", F_UNSIGNED)
              << field("leakTagIncarnation", T_LONG, "Leak Tag Incarnation",
                       F_UNSIGNED)
              << field("depth", T_INT, "Depth")
              << field("rootKind", T_STRING, "GC Root Kind")
              << field("totalHops", T_INT,
                       "Total Chain Length Before Truncation")
              << field("chain", T_CLASS, "Referrer Chain (Leaf to Root)",
                       F_CPOOL | F_ARRAY)
              << field("edges", T_STRING,
                       "Retention Edge per Hop (Leaf to Root)", F_ARRAY))

          << (type("datadog.ReferenceChainAbandoned",
                   T_REFERENCE_CHAIN_ABANDONED,
                   "Live Object Reference Chain Search Abandoned")
              << category("Datadog", "Profiling")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("reason", T_STRING, "Abandonment Reason")
              << field("passesRun", T_INT, "Passes Run")
              << field("frontierSize", T_INT, "Frontier Size")
              << field("hopCap", T_INT, "Hop Cap")
              << field("budget", T_INT, "Per-Pass Budget")
              << field("ttl", T_LONG, "Search TTL", F_DURATION_MILLIS)
              << field("elapsed", T_LONG, "Elapsed Time", F_DURATION_MILLIS))

          << (type("datadog.MallocArenaWarning", T_MALLOC_ARENA_WARNING,
                   "glibc Malloc Arena Warning")
              << category("Datadog", "Profiling")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("state", T_STRING, "Warning State")
              << field("arenaCount", T_INT, "Arena Count")
              << field("arenaLimit", T_INT, "Arena Limit")
              << field("arenaLimitSource", T_STRING, "Arena Limit Source")
              << field("onlineCpus", T_INT, "Online CPUs")
              << field("cpuQuotaMilli", T_INT, "CPU Quota (milli-CPUs)")
              << field("memoryLimit", T_LONG, "Memory Limit", F_BYTES)
              << field("memoryLimitSource", T_STRING, "Memory Limit Source")
              << field("maxHeap", T_LONG, "Max Heap", F_BYTES)
              << field("nativeHeadroom", T_LONG, "Native Headroom", F_BYTES)
              << field("headroomSource", T_STRING, "Headroom Source")
              << field("heapExceedsLimit", T_BOOLEAN,
                       "Max Heap Reaches Memory Limit")
              << field("freeHeldBytes", T_LONG, "Free Memory Held by glibc",
                       F_BYTES)
              << field("nonMainArenaBytes", T_LONG,
                       "Committed Memory of Non-Main Arenas", F_BYTES)
              << field("conditionMeasure", T_STRING, "Compared Measure")
              << field("thresholdPercent", T_INT, "Threshold (Percent)")
              << field("threadPrivateArenas", T_INT, "Thread-Private Arenas")
              << field("largestArenaBytes", T_LONG, "Largest Arena Size",
                       F_BYTES)
              << field("largestArenaMaxBytes", T_LONG,
                       "Largest Arena Peak Size", F_BYTES)
              << field("recommendedArenaMax", T_INT,
                       "Recommended MALLOC_ARENA_MAX")
              << field("glibcVersion", T_STRING, "glibc Version")
              << field("layout", T_STRING, "malloc_state Layout")
              << field("walkStatus", T_STRING, "Arena Walk Status"))

          << (type("datadog.LogicalTask", T_LOGICAL_TASK, "Logical Task")
                  << category("Datadog")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("localRootSpanId", T_LONG, "Local Root Span ID")
                  << field("spanId", T_LONG, "Span ID")
                  << field("taskId", T_INT, "Logical Task ID")
                  << field("taskType", T_ATTRIBUTE_VALUE, "Task Type", F_CPOOL)
                  << field("poolId", T_ATTRIBUTE_VALUE, "Pool ID", F_CPOOL)
                  << field("readyTime", T_LONG, "Ready Time", F_TIME_TICKS)
                  << field("flags", T_BYTE, "Logical Task Flags"))

          << (type("datadog.LogicalEdge", T_LOGICAL_EDGE, "Logical Edge")
                  << category("Datadog")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("localRootSpanId", T_LONG, "Local Root Span ID")
                  << field("fromTaskId", T_INT, "From Logical Task ID")
                  << field("toTaskId", T_INT, "To Logical Task ID")
                  << field("kind", T_BYTE, "Edge Kind"))

          << (type("datadog.MallocArenaStats", T_MALLOC_ARENA_STATS,
                   "glibc Malloc Arena Statistics")
              << category("Datadog", "Profiling")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("arenaCount", T_INT, "Arena Count")
              << field("nonMainArenaBytes", T_LONG,
                       "Committed Memory of Non-Main Arenas", F_BYTES)
              << field("freeHeldBytes", T_LONG, "Free Memory Held by glibc",
                       F_BYTES)
              << field("largestArenaBytes", T_LONG, "Largest Arena Size",
                       F_BYTES)
              << field("cpuQuotaMilli", T_INT, "CPU Quota (milli-CPUs)")
              << field("memoryLimit", T_LONG, "Memory Limit", F_BYTES)
              << field("maxHeap", T_LONG, "Max Heap", F_BYTES)
              << field("walkStatus", T_STRING, "Arena Walk Status"))

          << (type("datadog.Endpoint", T_ENDPOINT, "Endpoint")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
              << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
              << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
              << field("endpoint", T_STRING, "Endpoint", F_CPOOL)
              << field("operation", T_ATTRIBUTE_VALUE, "Operation", F_CPOOL)
              << field("localRootSpanId", T_LONG, "Local Root Span ID"))

          << (type("datadog.QueueTime", T_QUEUE_TIME, "Queue Time")
                  << category("Datadog")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("origin", T_THREAD, "Origin Thread", F_CPOOL)
                  << field("task", T_CLASS, "Task", F_CPOOL)
                  << field("scheduler", T_CLASS, "Scheduler", F_CPOOL)
                  << field("queueType", T_CLASS, "Queue Type", F_CPOOL)
                  << field("queueLength", T_INT, "Queue Length on Entry")
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID") ||
              contextAttributes)

          << (type("datadog.TaskBlock", T_TASK_BLOCK, "Task Block")
                  << category("Datadog")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("blocker", T_LONG, "Blocker Identity Hash")
                  << field("unblockingSpanId", T_LONG, "Unblocking Span ID")
                  << field("blockedTaskId", T_INT, "Blocked Logical Task ID")
                  << field("unblockingTaskId", T_INT, "Unblocking Logical Task ID")
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("observedBlockingState", T_THREAD_STATE,
                           "Observed Blocking State", F_CPOOL)
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID") ||
              contextAttributes)

          << (type("datadog.HeapUsage", T_HEAP_USAGE, "JVM Heap Usage")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("size", T_LONG, "Current Heap Usage", F_BYTES)
              << field("isLive", T_BOOLEAN, "After GC"))

          << (type("jdk.CPULoad", T_CPU_LOAD, "CPU Load")
              << category("Operating System", "Processor")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("jvmUser", T_FLOAT, "JVM User", F_PERCENTAGE)
              << field("jvmSystem", T_FLOAT, "JVM System", F_PERCENTAGE)
              << field("machineTotal", T_FLOAT, "Machine Total", F_PERCENTAGE))

          << (type("jdk.ActiveRecording", T_ACTIVE_RECORDING,
                   "java-profiler Recording")
              << category("Flight Recorder")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
              << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
              << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
              << field("id", T_LONG, "Id") << field("name", T_STRING, "Name")
              << field("destination", T_STRING, "Destination")
              << field("maxAge", T_LONG, "Max Age", F_DURATION_MILLIS)
              << field("flushInterval", T_LONG, "Flush Interval",
                       F_DURATION_MILLIS, VM::hotspot_version() >= 14)
              << field("maxSize", T_LONG, "Max Size", F_BYTES)
              << field("recordingStart", T_LONG, "Start Time", F_TIME_MILLIS)
              << field("recordingDuration", T_LONG, "Recording Duration",
                       F_DURATION_MILLIS))

          << (type("jdk.ActiveSetting", T_ACTIVE_SETTING,
                   "java-profiler Setting")
              << category("Flight Recorder")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
              << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
              << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
              << field("id", T_LONG, "Event Id")
              << field("name", T_STRING, "Setting Name")
              << field("value", T_STRING, "Setting Value"))

          << (type("datadog.ProfilerSetting", T_DATADOG_SETTING,
                   "Profiler Configuration Setting")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
              << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
              << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
              << field("name", T_STRING, "Setting Name")
              << field("value", T_STRING, "Setting Value")
              << field("unit", T_STRING, "Setting Unit"))

          << (type("datadog.DatadogProfilerConfig", T_DATADOG_PROFILER_CONFIG,
                   "Datadog Profiler Configuration")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
              << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
              << field("cpuInterval", T_LONG, "CPU Sampling Interval",
                       F_DURATION_MILLIS)
              << field("wallInterval", T_LONG, "Wall Sampling Interval",
                       F_DURATION_MILLIS)
              << field("allocInterval", T_LONG, "Allocation Sampling Interval",
                       F_BYTES)
              << field("memleakInterval", T_LONG, "MemLeak Sampling Interval",
                       F_BYTES)
              << field("memleakCapacity", T_LONG, "MemLeak Sampling Capacity")
              << field("memleakTrackPercent", T_LONG,
                       "MemLeak Subsampling Percentage")
              << field("gcGenerations", T_BOOLEAN, "GC Generations Tracking")
              << field("modeMask", T_INT, "Profiling mode bitmask")
              << field("version", T_STRING, "Version")
              << field("cpuEngine", T_STRING, "CPU Engine"))

          << (type("datadog.DatadogProfilerClassRefCache",
                   T_DATADOG_CLASSREF_CACHE, "Datadog ClassRef Cache Stats")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("size", T_LONG, "Cache Size", F_BYTES))

          << (type("datadog.ProfilerCounter", T_DATADOG_COUNTER,
                   "Datadog Profiler Internal Counter")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("name", T_COUNTER_NAME, "Name")
              << field("count", T_LONG, "Count"))

          << (type("datadog.UnwindFailure", T_UNWIND_FAILURE, "Unwind Failure")
              << category("Datadog")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("kind", T_STRING, "Kind")
              << field("name", T_STRING, "Name")
              << field("count", T_LONG, "Count"))

          << (type("datadog.NativeMemoryAllocation", T_MALLOC, "Native Memory Allocation")
                  << category("Datadog", "Profiling")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("address", T_LONG, "Address", F_ADDRESS)
                  << field("size", T_LONG, "Size", F_BYTES)
                  << field("weight", T_FLOAT, "Sample weight")
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID") ||
              contextAttributes)

          << (type("datadog.NativeSocketEvent", T_NATIVE_SOCKET, "Native Socket I/O")
                  << category("Datadog", "Profiling")
                  << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
                  << field("eventThread", T_THREAD, "Event Thread", F_CPOOL)
                  << field("stackTrace", T_STACK_TRACE, "Stack Trace", F_CPOOL)
                  << field("duration", T_LONG, "Duration", F_DURATION_TICKS)
                  << field("operation", T_STRING, "Operation")
                  << field("remoteAddress", T_STRING, "Remote Address")
                  << field("bytesTransferred", T_LONG, "Bytes Transferred", F_BYTES)
                  << field("weight", T_FLOAT, "Sample weight")
                  << field("spanId", T_LONG, "Span ID")
                  << field("localRootSpanId", T_LONG, "Local Root Span ID") ||
              contextAttributes)

          << (type("jdk.OSInformation", T_OS_INFORMATION, "OS Information")
              << category("Operating System")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("osVersion", T_STRING, "OS Version"))

          << (type("jdk.CPUInformation", T_CPU_INFORMATION, "CPU Information")
              << category("Operating System", "Processor")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("cpu", T_STRING, "Type")
              << field("description", T_STRING, "Description")
              << field("sockets", T_INT, "Sockets", F_UNSIGNED)
              << field("cores", T_INT, "Cores", F_UNSIGNED)
              << field("hwThreads", T_INT, "Hardware Threads", F_UNSIGNED))

          << (type("jdk.JVMInformation", T_JVM_INFORMATION, "JVM Information")
              << category("Java Virtual Machine")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("jvmName", T_STRING, "JVM Name")
              << field("jvmVersion", T_STRING, "JVM Version")
              << field("jvmArguments", T_STRING, "JVM Command Line Arguments")
              << field("jvmFlags", T_STRING, "JVM Settings File Arguments")
              << field("javaArguments", T_STRING, "Java Application Arguments")
              << field("jvmStartTime", T_LONG, "JVM Start Time", F_TIME_MILLIS)
              << field("pid", T_LONG, "Process Identifier"))

          << (type("jdk.InitialSystemProperty", T_INITIAL_SYSTEM_PROPERTY,
                   "Initial System Property")
              << category("Java Virtual Machine")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("key", T_STRING, "Key")
              << field("value", T_STRING, "Value"))

          << (type("jdk.NativeLibrary", T_NATIVE_LIBRARY, "Native Library")
              << category("Java Virtual Machine", "Runtime")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("name", T_STRING, "Name")
              << field("baseAddress", T_LONG, "Base Address", F_ADDRESS)
              << field("topAddress", T_LONG, "Top Address", F_ADDRESS)
              << field("buildId", T_STRING, "GNU Build ID")
              << field("loadBias", T_LONG, "Load Bias", F_ADDRESS))

          << (type("profiler.Log", T_LOG, "Log Message")
              << category("Profiler")
              << field("startTime", T_LONG, "Start Time", F_TIME_TICKS)
              << field("level", T_LOG_LEVEL, "Level", F_CPOOL)
              << field("message", T_STRING, "Message"))

          << (type("jdk.jfr.Label", T_LABEL, NULL) << field("value", T_STRING))

          << (type("jdk.jfr.Category", T_CATEGORY, NULL)
              << field("value", T_STRING, NULL, F_ARRAY))

          << (type("jdk.jfr.Timestamp", T_TIMESTAMP, "Timestamp")
              << field("value", T_STRING))

          << (type("jdk.jfr.Timespan", T_TIMESPAN, "Timespan")
              << field("value", T_STRING))

          << (type("jdk.jfr.DataAmount", T_DATA_AMOUNT, "Data Amount")
              << field("value", T_STRING))

          << type("jdk.jfr.MemoryAddress", T_MEMORY_ADDRESS, "Memory Address")

          << type("jdk.jfr.Unsigned", T_UNSIGNED, "Unsigned Value")

          << type("jdk.jfr.Percentage", T_PERCENTAGE, "Percentage"))

      << element("region")
             .attribute("locale", "en_US")
             .attribute("gmtOffset", "0");

  // The map is used only during construction
  _string_map.clear();

  _initialized = true;
}
