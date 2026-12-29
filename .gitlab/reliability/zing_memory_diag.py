#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Stream memcg and build-process samples for the disposable Zing diagnostic."""

import datetime
import os
from pathlib import Path, PurePosixPath
import re
import signal
import subprocess


INTERVAL_SECONDS = 3
MAX_PROCESSES = 8
CMDLINE_BYTES = 16 * 1024
LOGS = Path("build/zing-memory-diag")
CHAOS_JAR = Path("ddprof-stresstest/build/libs/chaos.jar")
GRADLE = [":ddprof-stresstest:chaosJar", "-q", "--no-daemon"]
GRADLE_HEAP = "-Xmx2048m"
KOTLIN_HEAP = "-Xmx1024m"
JAVA_ROLES = {
    b"org.gradle.wrapper.GradleWrapperMain": "gradle-client",
    b"org.gradle.launcher.daemon.bootstrap.GradleDaemon": "gradle-daemon",
    b"org.jetbrains.kotlin.daemon.KotlinCompileDaemon": "kotlin-daemon",
    b"worker.org.gradle.process.internal.worker.GradleWorkerMain": "gradle-worker",
}


def trace(message):
    now = datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="milliseconds")
    print(f"zing-mem {now} {message}", flush=True)


def read_text(path):
    try:
        return path.read_text(encoding="ascii", errors="surrogateescape")
    except OSError:
        return ""


def number(value):
    return int(value) if re.fullmatch(r"[0-9]{1,20}", value) else None


def counters(path, keys):
    result = {}
    for line in read_text(path).splitlines():
        fields = line.split()
        if len(fields) == 2 and fields[0] in keys:
            result[fields[0]] = number(fields[1])
    return result


def unescape_mount(path):
    return re.sub(r"\\([0-7]{3})", lambda m: chr(int(m[1], 8)), path)


def memory_cgroup(proc, pid):
    """Match process membership to the mounted subtree, not the host root."""
    membership = {}
    for line in read_text(proc / "self/cgroup").splitlines():
        fields = line.split(":", 2)
        if len(fields) != 3 or not fields[2].startswith("/"):
            continue
        hierarchy, controllers, path = fields
        if "memory" in controllers.split(","):
            membership[1] = PurePosixPath(path)
        elif hierarchy == "0" and not controllers:
            membership[2] = PurePosixPath(path)

    version = 1 if 1 in membership else 2
    if version not in membership:
        return None
    for line in read_text(proc / "self/mountinfo").splitlines():
        head, _, tail = line.partition(" - ")
        mount, fs = head.split(), tail.split()
        if len(mount) < 5 or len(fs) < 3:
            continue
        if version == 1 and not (fs[0] == "cgroup" and "memory" in fs[2].split(",")):
            continue
        if version == 2 and fs[0] != "cgroup2":
            continue
        root = PurePosixPath(unescape_mount(mount[3]))
        point = Path(unescape_mount(mount[4]))
        member = membership[version]
        relative_paths = []
        if member.is_relative_to(root):
            relative_paths.append(member.relative_to(root))
        # A private cgroup namespace can report membership relative to the mount.
        relative_paths.append(member.relative_to("/"))
        for relative in relative_paths:
            if ".." in relative.parts:
                continue
            candidate = point / relative
            if str(pid) in read_text(candidate / "cgroup.procs").splitlines():
                return version, candidate
    return None


def memory_sample(cgroup):
    if cgroup is None:
        return {}, {}, True
    version, path = cgroup
    if version == 2:
        scalar = {"current_B": "memory.current", "limit_B": "memory.max", "peak_B": "memory.peak"}
        stat_keys = ("anon", "file", "kernel", "slab")
        event_file = "memory.events"
        event_keys = ("max", "oom", "oom_kill", "oom_group_kill")
    else:
        scalar = {
            "current_B": "memory.usage_in_bytes", "limit_B": "memory.limit_in_bytes",
            "peak_B": "memory.max_usage_in_bytes", "kmem_B": "memory.kmem.usage_in_bytes",
        }
        stat_keys = ("total_rss", "total_cache", "total_slab")
        event_file = "memory.oom_control"
        event_keys = ("under_oom", "oom_kill")

    usage = {}
    for key, filename in scalar.items():
        raw = read_text(path / filename).strip()
        usage[key] = "max" if version == 2 and key == "limit_B" and raw == "max" else number(raw)
    stat = counters(path / "memory.stat", stat_keys)
    usage.update({f"{key}_B": stat.get(key) for key in stat_keys})
    events = counters(path / event_file, event_keys)
    if version == 1:
        # v1 failcnt counts limit hits, not OOM kills.
        events["failcnt"] = number(read_text(path / "memory.failcnt").strip())
        event_keys += ("failcnt",)
    oom_key = "oom" if version == 2 else "under_oom"
    partial = (usage["current_B"] is None or usage["limit_B"] is None
               or not any(value is not None for value in stat.values())
               or events.get(oom_key) is None or events.get("oom_kill") is None)
    return usage, {key: events.get(key) for key in event_keys}, partial


def proc_identity(proc_dir):
    """Parse PPid, process group and start time without trusting the comm field."""
    fields = read_text(proc_dir / "stat").rpartition(")")[2].split()
    if len(fields) < 20:
        return None
    ppid, pgid, start = (number(fields[i]) for i in (1, 2, 19))
    return (ppid, pgid, start) if None not in (ppid, pgid, start) else None


def proc_details(proc_dir):
    """Expose only a fixed role and a validated heap flag before the main class."""
    try:
        with (proc_dir / "cmdline").open("rb", buffering=0) as args_file:
            args = args_file.read(CMDLINE_BYTES).split(b"\0")[:-1]
    except OSError:
        return "build", None
    if not args or args[0].rsplit(b"/", 1)[-1] != b"java":
        return "build", None
    xmx = None
    for i, arg in enumerate(args[1:], 1):
        if arg in JAVA_ROLES:
            return JAVA_ROLES[arg], xmx
        if arg == b"-jar":
            if i + 1 < len(args) and args[i + 1].endswith(b"/gradle-wrapper.jar"):
                return "gradle-client", xmx
            break
        match = re.fullmatch(rb"-Xmx([1-9][0-9]{0,11}[kKmMgG]?)", arg)
        if match:
            xmx = match[1].decode("ascii").lower()
    return "java", None


def proc_memory(proc_dir):
    metrics = {}
    for line in read_text(proc_dir / "status").splitlines():
        key, _, value = line.partition(":")
        if key in ("VmRSS", "VmHWM", "RssAnon"):
            fields = value.split()
            if len(fields) == 2 and fields[1] == "kB":
                metrics[key] = number(fields[0])
    return tuple(metrics.get(key) for key in ("VmRSS", "VmHWM", "RssAnon"))


class BuildProcesses:
    """Keep observed descendants across reparenting, keyed by PID and start time."""

    def __init__(self, proc):
        self.proc = proc
        self.seen = {}

    def sample(self, build_pid):
        if build_pid is None and not self.seen:
            return "none"
        all_procs = {}
        try:
            with os.scandir(self.proc) as entries:
                for entry in entries:
                    pid = number(entry.name)
                    if pid is not None:
                        identity = proc_identity(self.proc / entry.name)
                        if identity is not None:
                            all_procs[pid] = identity
        except OSError:
            return "unavailable"

        selected = {pid for pid, (_, pgid, start) in all_procs.items()
                    if pid == build_pid or pgid == build_pid or self.seen.get(pid) == start}
        while True:
            children = {pid for pid, (ppid, _, _) in all_procs.items() if ppid in selected} - selected
            if not children:
                break
            selected.update(children)
        self.seen = {pid: all_procs[pid][2] for pid in selected}

        samples = []
        for pid in selected:
            proc_dir = self.proc / str(pid)
            rss, hwm, anon = proc_memory(proc_dir)
            if rss is None:
                continue
            role, xmx = proc_details(proc_dir)
            identity = proc_identity(proc_dir)
            if identity is not None and identity[2] == self.seen[pid]:
                samples.append((rss, pid, role, hwm, anon, xmx))
        samples.sort(reverse=True)
        # Preserve the largest of each known role, then fill with top RSS.
        known = {}
        for sample in samples:
            if sample[2] not in ("build", "java"):
                known.setdefault(sample[2], sample)
        top = list(known.values())
        top += [sample for sample in samples if sample not in top][:MAX_PROCESSES - len(top)]
        return ",".join(f"{role}#{pid}:{rss}/{shown(hwm)}/{shown(anon)}/{shown(xmx)}"
                        for rss, pid, role, hwm, anon, xmx in top) or "none"


def shown(value):
    return value if value is not None else "na"


def sample(phase, point, cgroup, processes, build_pid=None):
    usage, events, partial = memory_sample(cgroup)
    cg = f"v{cgroup[0]}" if cgroup else "unavailable"
    metrics = " ".join(f"{key}={shown(value)}" for key, value in usage.items())
    event_metrics = " ".join(f"event.{key}={shown(value)}" for key, value in events.items())
    procs = processes.sample(build_pid)
    trace(f"phase={phase} point={point} cg={cg} cg_read={'partial' if partial else 'ok'} "
          f"{metrics} {event_metrics} proc(rss_kib/hwm_kib/anon_kib/argv_xmx)={procs}")
    return events


def counter_change(samples, key):
    """An observed increase is conclusive; no increase requires both phase endpoints."""
    values = [events[key] for events in samples if events.get(key) is not None]
    if any(last > first for first, last in zip(values, values[1:])):
        return "yes"
    if samples[0].get(key) is not None and samples[-1].get(key) is not None and values[0] == values[-1]:
        return "no"
    return "unknown"


def phase_memory_evidence(samples, version):
    kill = counter_change(samples, "oom_kill")
    if version == 1:
        limit_hits = counter_change(samples, "failcnt")
        states = [events.get("under_oom") for events in samples]
        pressure = "yes" if 1 in states else "no" if all(value == 0 for value in states) else "unknown"
    else:
        limit_hits = counter_change(samples, "max")
        pressure = counter_change(samples, "oom")
        # A group kill is positive evidence, but an unchanged group count says nothing about individual kills.
        if counter_change(samples, "oom_group_kill") == "yes":
            kill = "yes"
    return limit_hits, pressure, kill


def java_heap_error_marker(wrapper_log, first_arg):
    """Scan only the expected per-invocation wrapper log target; emit no raw text."""
    label = first_arg.replace("/", "_").replace(":", "_").encode("ascii")
    marker = b"Java heap space"
    try:
        with wrapper_log.open("rb") as log:
            header = log.readline(1024)
        match = re.search(rb" \(full log: (build/logs/[0-9]{8}-[0-9]{6}-"
                          + re.escape(label) + rb"\.log)\)\n$", header)
        if not match:
            return "unknown"
        with Path(match[1].decode("ascii")).open("rb") as log:
            first = log.read(64 * 1024)
            if not first:
                return "unknown"
            chunk, tail = first, b""
            while chunk:
                if marker in tail + chunk:
                    return "yes"
                tail = chunk[-(len(marker) - 1):]
                chunk = log.read(64 * 1024)
    except OSError:
        return "unknown"
    return "no"


def stop_build(build, signum):
    try:
        os.killpg(build.pid, signum)
        build.wait(timeout=3)
    except subprocess.TimeoutExpired:
        try:
            os.killpg(build.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        build.wait()
    except ProcessLookupError:
        build.wait()


def run_build(phase, args, cgroup, processes, stopping):
    before = sample(phase, "before", cgroup, processes)
    if stopping():
        return 128 + stopping(), False
    wrapper_log = LOGS / f"gradle-{phase}.log"
    try:
        with wrapper_log.open("w") as log:
            # A new session lets the driver forward cancellation to the build group.
            build = subprocess.Popen([".claude/commands/build-and-summarize", *args],
                                     stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
    except OSError:
        trace(f"phase={phase} could not launch or log Gradle; no build evidence for this phase")
        return 125, False
    events = [before]
    while not stopping():
        try:
            build.wait(timeout=INTERVAL_SECONDS)
            break
        except subprocess.TimeoutExpired:
            events.append(sample(phase, "during", cgroup, processes, build.pid))
    if stopping():
        stop_build(build, stopping())
    events.append(sample(phase, "after", cgroup, processes, build.pid))
    limit_hits, pressure, kill = phase_memory_evidence(events, cgroup[0] if cgroup else None)
    rc = build.returncode
    status = 128 + stopping() if stopping() else (128 - rc if rc < 0 else rc)
    heap_error = java_heap_error_marker(wrapper_log, args[0])
    trace(f"phase={phase} build_exit={status} cgroup_limit_hits={limit_hits} cgroup_oom_pressure={pressure} "
          f"cgroup_oom_kill_observed={kill} java_heap_error_marker={heap_error}")
    return status, pressure == "yes" or kill == "yes"


def clear_jar():
    try:
        CHAOS_JAR.unlink(missing_ok=True)
        CHAOS_JAR.with_suffix(".jar.ok").unlink(missing_ok=True)
        return True
    except OSError:
        trace("could not remove chaos.jar or its readiness stamp")
        return False


def main():
    stopping = 0

    def remember_signal(signum, _frame):
        nonlocal stopping
        stopping = stopping or signum

    for sig in (signal.SIGINT, signal.SIGTERM):
        signal.signal(sig, remember_signal)

    proc = Path("/proc")
    cgroup = memory_cgroup(proc, os.getpid())
    if cgroup is None:
        trace("could not locate a readable v1/v2 memory cgroup for this container; Gradle will still run")
    processes = BuildProcesses(proc)
    if not clear_jar():
        return 1
    status, cgroup_oom = run_build("default", GRADLE, cgroup, processes, lambda: stopping)
    if status == 0:
        return check_jar()
    if status >= 125:
        trace("not retrying after a signal-class exit or launch failure")
        return status
    if cgroup_oom:
        trace("not retrying after observed cgroup OOM pressure or kill evidence")
        return status
    if not clear_jar():
        return status
    # The wrapper derives its log filename from the first argument and timestamp.
    trace(f"retrying with Gradle {GRADLE_HEAP} and Kotlin {KOTLIN_HEAP}; reusing this job's Gradle cache")
    args = [f"-Dorg.gradle.jvmargs={GRADLE_HEAP}", f"-Pkotlin.daemon.jvmargs={KOTLIN_HEAP}", *GRADLE]
    status, _ = run_build("heap2g_kotlin1g", args, cgroup, processes, lambda: stopping)
    return status if status else check_jar()


def check_jar():
    if CHAOS_JAR.is_file():
        return 0
    trace("Gradle exited 0 without producing chaos.jar; not retrying")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
