#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.

import contextlib
import io
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock

import yaml


ROOT = Path(__file__).resolve().parents[3]
SCRIPTS = ROOT / ".gitlab/reliability"
sys.path.insert(0, str(SCRIPTS))
import zing_memory_diag as diag


class FixtureTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.proc = self.root / "proc"

    def put(self, path, content):
        file = self.root / path
        file.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            file.write_bytes(content)
        else:
            file.write_text(content)
        return file

    def executable(self, path, content):
        file = self.put(path, content)
        file.chmod(0o755)
        return file

    def v2(self, mount_root="/cluster/pod", member="/cluster/pod/build", leaf="build"):
        self.put("proc/self/cgroup", f"0::{member}\n")
        mount = self.root / "cgroup mount"
        escaped = str(mount).replace(" ", r"\040")
        self.put("proc/self/mountinfo", f"17 1 0:1 {mount_root} {escaped} rw - cgroup2 cgroup rw\n")
        self.put(mount / leaf / "cgroup.procs", "42\n")
        return mount / leaf

    def metrics_v2(self, path):
        for name, data in {
            "memory.current": "48000\n", "memory.max": "8000000000\n", "memory.peak": "92000\n",
            "memory.stat": "anon 30000\nfile 18000\nkernel 1000\nslab 400\nsecret 42\n",
            "memory.events": "max 1\noom 0\noom_kill 0\noom_group_kill 0\n",
        }.items():
            self.put(path / name, data)

    def process(self, pid, ppid, pgid, start, rss, args, hwm=900, anon=100):
        fields = ["S", str(ppid), str(pgid), *(["0"] * 16), str(start)]
        self.put(f"proc/{pid}/stat", f"{pid} (x ) sensitive-process) " + " ".join(fields) + "\n")
        self.put(f"proc/{pid}/status", f"VmRSS: {rss} kB\nVmHWM: {hwm} kB\nRssAnon: {anon} kB\n")
        self.put(f"proc/{pid}/cmdline", args)


class SamplerTest(FixtureTest):
    def test_v2_subtree_mapping_and_exact_trace_fields(self):
        path = self.v2()
        self.metrics_v2(path)
        cgroup = diag.memory_cgroup(self.proc, 42)
        self.assertEqual(cgroup, (2, path))
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            events = diag.sample("default", "before", cgroup, diag.BuildProcesses(self.proc))
        self.assertEqual(events, {"max": 1, "oom": 0, "oom_kill": 0, "oom_group_kill": 0})
        self.assertRegex(output.getvalue(), r"^zing-mem \d{4}-\d\d-\d\dT[^ ]+\+00:00 "
                         r"phase=default point=before cg=v2 cg_read=ok current_B=48000 limit_B=8000000000 "
                         r"peak_B=92000 anon_B=30000 file_B=18000 kernel_B=1000 slab_B=400 "
                         r"event.max=1 event.oom=0 event.oom_kill=0 event.oom_group_kill=0 "
                         r"proc\(rss_kib/hwm_kib/anon_kib/argv_xmx\)=none\n$")
        self.assertNotIn("cgroup mount", output.getvalue())

    def test_private_namespace_mount_and_optional_unlimited_peak(self):
        path = self.v2(member="/", leaf="")
        self.metrics_v2(path)
        self.put(path / "memory.max", "max\n")
        (path / "memory.peak").unlink()
        cg = diag.memory_cgroup(self.proc, 42)
        self.assertEqual(cg, (2, path))
        usage, _, partial = diag.memory_sample(cg)
        self.assertEqual(usage["limit_B"], "max")
        self.assertIsNone(usage["peak_B"])
        self.assertFalse(partial)
        self.put(path / "memory.events", "max 1\noom 0\n")
        _, events, partial = diag.memory_sample(cg)
        self.assertEqual(events["oom"], 0)
        self.assertIsNone(events["oom_kill"])
        self.assertTrue(partial)
        self.put(path / "memory.current", "not-a-number\n")
        (path / "memory.events").unlink()
        usage, events, partial = diag.memory_sample(cg)
        self.assertIsNone(usage["current_B"])
        self.assertIsNone(events["oom"])
        self.assertTrue(partial)

    def test_rejects_nonmember_and_escaping_cgroup_paths(self):
        path = self.v2()
        self.assertIsNone(diag.memory_cgroup(self.proc, 4))
        self.v2(member="/cluster/pod/../escape", leaf="")
        self.put(path.parent.parent / "escape/cgroup.procs", "42\n")
        self.assertIsNone(diag.memory_cgroup(self.proc, 42))
        self.assertEqual(diag.memory_sample(None), ({}, {}, True))

    def test_v1_memory_controller_and_failcnt_is_not_oom(self):
        self.put("proc/self/cgroup", "0::/unified\n2:cpu,cpuacct:/pod\n4:memory:/pod/build\n")
        self.put("proc/self/mountinfo", f"1 0 0:1 / {self.root}/cpu rw - cgroup cgroup rw,cpu\n"
                 f"2 0 0:2 / {self.root}/mem rw - cgroup cgroup rw,memory\n")
        path = self.root / "mem/pod/build"
        for name, data in {
            "cgroup.procs": "42\n", "memory.usage_in_bytes": "48000\n", "memory.limit_in_bytes": "8000000000\n",
            "memory.max_usage_in_bytes": "92000\n", "memory.kmem.usage_in_bytes": "600\n",
            "memory.stat": "rss 12\ncache 15\ntotal_rss 30000\ntotal_cache 18000\ntotal_slab 210\n",
            "memory.oom_control": "oom_kill_disable 0\nunder_oom 0\noom_kill 2\n", "memory.failcnt": "3\n",
        }.items():
            self.put(path / name, data)
        cg = diag.memory_cgroup(self.proc, 42)
        self.assertEqual(cg, (1, path))
        usage, events, partial = diag.memory_sample(cg)
        self.assertEqual(usage, {"current_B": 48000, "limit_B": 8000000000, "peak_B": 92000, "kmem_B": 600,
                                 "total_rss_B": 30000, "total_cache_B": 18000, "total_slab_B": 210})
        self.assertEqual(events, {"under_oom": 0, "oom_kill": 2, "failcnt": 3})
        self.assertFalse(partial)
        self.assertEqual(diag.phase_memory_evidence([{**events, "failcnt": 1}, events], 1), ("yes", "no", "no"))
        self.assertEqual(diag.phase_memory_evidence([{**events, "oom_kill": 1}, events], 1), ("no", "no", "yes"))
        self.assertEqual(diag.phase_memory_evidence([events, {**events, "under_oom": 1}], 1), ("no", "yes", "no"))
        (path / "memory.oom_control").write_text("under_oom 0\n")
        _, missing_kill, partial = diag.memory_sample(cg)
        self.assertTrue(partial)
        self.assertEqual(diag.phase_memory_evidence([missing_kill, missing_kill], 1), ("no", "no", "unknown"))

    def test_kill_observation_requires_an_increase_or_a_complete_unchanged_window(self):
        for counts, expected in [((None, None), "unknown"), ((None, 1), "unknown"), ((1, None), "unknown"),
                                 ((2, 1), "unknown"), ((1, None, 1), "no"), ((1, 2), "yes"),
                                 ((None, 1, 2, None), "yes")]:
            with self.subTest(counts=counts):
                samples = [{"oom_kill": count, "oom_group_kill": 0} for count in counts]
                self.assertEqual(diag.phase_memory_evidence(samples, 2), ("unknown", "unknown", expected))
        self.assertEqual(diag.phase_memory_evidence([{"oom_group_kill": 1}, {"oom_group_kill": 2}], 2),
                         ("unknown", "unknown", "yes"))

    def test_descendants_roles_bounds_and_pid_reuse(self):
        client = b"/jdk/bin/java\0-jar\0/work/gradle-wrapper.jar\0--token=PRIVATE\0"
        daemon = b"/jdk/bin/java\0-Xmx2g\0-Xmx3072M\0org.gradle.launcher.daemon.bootstrap.GradleDaemon\0"
        kotlin = b"/jdk/bin/java\0-Xmx3g\0-XmxSECRET\0org.jetbrains.kotlin.daemon.KotlinCompileDaemon\0"
        worker = b"/jdk/bin/java\0worker.org.gradle.process.internal.worker.GradleWorkerMain\0-Xmx99g\0"
        self.process(100, 1, 100, 10, 50, client)
        self.process(101, 100, 101, 11, 500, daemon)
        self.process(102, 101, 102, 12, 200, kotlin, hwm="invalid")
        self.process(103, 1, 100, 13, 80, worker)
        self.process(999, 1, 999, 14, 9999, kotlin)
        for pid in range(200, 212):
            self.process(pid, 100, 100, 1, 900 + pid, b"/private/native-tool\0SECRET\0")
        tracker = diag.BuildProcesses(self.proc)
        procs = tracker.sample(100).split(",")
        self.assertEqual(len(procs), 8)
        self.assertEqual(procs[:4], ["gradle-daemon#101:500/900/100/3072m", "kotlin-daemon#102:200/na/100/3g",
                                    "gradle-worker#103:80/900/100/na", "gradle-client#100:50/900/100/na"])
        self.assertEqual(procs[4:], [f"build#{pid}:{900 + pid}/900/100/na" for pid in range(211, 207, -1)])
        self.process(102, 1, 102, 12, 200, kotlin)
        self.process(101, 1, 101, 15, 10000, daemon)
        after = tracker.sample(None)
        self.assertIn("kotlin-daemon#102:200/900/100/3g", after)
        self.assertNotIn("#101:", after)
        self.assertNotIn("#999:", after)
        self.assertNotIn("sensitive-process", after)
        self.assertNotIn("SECRET", after)
        self.assertNotIn("PRIVATE", after)

    def test_role_does_not_match_beyond_read_cap_or_embedded_arguments(self):
        self.process(100, 1, 100, 10, 50, b"java\0--secret=org.jetbrains.kotlin.daemon.KotlinCompileDaemon\0"
                     + b"x" * diag.CMDLINE_BYTES + b"\0org.jetbrains.kotlin.daemon.KotlinCompileDaemon\0")
        self.assertEqual(diag.BuildProcesses(self.proc).sample(100), "java#100:50/900/100/na")


class BuildTest(FixtureTest):
    def setUp(self):
        super().setUp()
        logs = self.root / diag.LOGS
        logs.mkdir(parents=True)
        wrapper = self.root / ".claude/commands/build-and-summarize"
        wrapper.parent.mkdir(parents=True)
        shutil.copy2(ROOT / ".claude/commands/build-and-summarize", wrapper)
        self.executable("gradlew", """#!/usr/bin/env bash
set -eu
jar=ddprof-stresstest/build/libs/chaos.jar
printf '%s\n' "$*" >> calls.log
printf 'PRIVATE Gradle payload\n'
printf 'PRIVATE_GRADLE_STDERR %s\n' "${GRADLE_OPTS:-}" >&2
if [[ -n "${BUILD_DELAY:-}" ]]; then sleep "$BUILD_DELAY"; fi
if [[ -e "$jar" || -e "$jar.ok" ]]; then exit 7; fi
mkdir -p "$(dirname "$jar")"
if [[ "$*" == *-Xmx2048m* ]]; then
  [[ "${RETRY_STATUS:-0}" == 0 ]] || exit "$RETRY_STATUS"
elif [[ "${FIRST_STATUS:-0}" != 0 ]]; then
  printf 'partial' > "$jar"
  if [[ -n "${EVENTS_FILE:-}" ]]; then printf '%s' "$AFTER_EVENTS" > "$EVENTS_FILE"; fi
  printf '* What went wrong:\n> PRIVATE_WRAPPER_SUMMARY\n* Try:\n' >&2
  if [[ -n "${HEAP_ERROR:-}" ]]; then printf 'java.lang.OutOfMemoryError: Java heap space\n' >&2; fi
  exit "$FIRST_STATUS"
fi
[[ -n "${NO_JAR:-}" ]] || touch "$jar"
""")
        self.cgroup = self.v2()
        self.metrics_v2(self.cgroup)

    def run_build(self, *, cgroup_available=True, **env):
        cwd = Path.cwd()
        self.addCleanup(os.chdir, cwd)
        os.chdir(self.root)
        output = io.StringIO()
        cgroup = (2, self.cgroup) if cgroup_available else None
        with mock.patch.dict(os.environ, {"GRADLE_OPTS": "-Dprobe=PRIVATE_GRADLE_OPT", **env}), \
             mock.patch.object(diag.signal, "signal"), mock.patch.object(diag, "memory_cgroup", return_value=cgroup), \
             mock.patch.object(diag, "BuildProcesses", return_value=diag.BuildProcesses(self.proc)), \
             contextlib.redirect_stdout(output), contextlib.redirect_stderr(output):
            rc = diag.main()
        calls = (self.root / "calls.log").read_text().splitlines()
        self.assertNotIn("PRIVATE", output.getvalue())
        return rc, calls, output.getvalue()

    def test_ordinary_failure_retries_and_keeps_distinct_logs(self):
        self.put(diag.CHAOS_JAR, "stale jar")
        self.put(diag.CHAOS_JAR.with_suffix(".jar.ok"), "stale stamp")
        status, calls, output = self.run_build(FIRST_STATUS="1", HEAP_ERROR="1")
        self.assertEqual(status, 0)
        self.assertEqual(calls, [":ddprof-stresstest:chaosJar -q --no-daemon -i --console=plain",
                                 "-Dorg.gradle.jvmargs=-Xmx2048m -Pkotlin.daemon.jvmargs=-Xmx1024m "
                                 ":ddprof-stresstest:chaosJar -q --no-daemon -i --console=plain"])
        self.assertIn("phase=default build_exit=1 cgroup_limit_hits=no cgroup_oom_pressure=no "
                      "cgroup_oom_kill_observed=no java_heap_error_marker=yes", output)
        self.assertIn("phase=heap2g_kotlin1g build_exit=0 cgroup_limit_hits=no cgroup_oom_pressure=no "
                      "cgroup_oom_kill_observed=no java_heap_error_marker=no", output)
        self.assertIn("phase=default point=before", output)
        paths = sorted((self.root / "build/logs").glob("*.log"))
        self.assertEqual(len(paths), 2)
        self.assertTrue(all("PRIVATE_GRADLE_STDERR -Dprobe=PRIVATE_GRADLE_OPT" in path.read_text() for path in paths))
        self.assertIn("PRIVATE_WRAPPER_SUMMARY", (self.root / diag.LOGS / "gradle-default.log").read_text())

    def test_unavailable_cgroup_does_not_block_default_build_or_phase_samples(self):
        self.assertTrue(2 <= diag.INTERVAL_SECONDS <= 5)
        with mock.patch.object(diag, "INTERVAL_SECONDS", 0.02):
            status, calls, output = self.run_build(cgroup_available=False, BUILD_DELAY="0.12")
        self.assertEqual(status, 0)
        self.assertEqual(len(calls), 1)
        self.assertIn("could not locate a readable v1/v2 memory cgroup", output)
        for point in ("before", "during", "after"):
            self.assertIn(f"phase=default point={point} cg=unavailable cg_read=partial", output)
        self.assertIn("build_exit=0 cgroup_limit_hits=unknown cgroup_oom_pressure=unknown "
                      "cgroup_oom_kill_observed=unknown", output)
        self.assertNotIn("phase=heap2g_kotlin1g", output)

    def test_signal_class_exit_does_not_retry(self):
        status, calls, output = self.run_build(FIRST_STATUS="137")
        self.assertEqual(status, 137)
        self.assertEqual(len(calls), 1)
        self.assertIn("build_exit=137 cgroup_limit_hits=no cgroup_oom_pressure=no cgroup_oom_kill_observed=no", output)
        self.assertNotIn("phase=heap2g_kotlin1g", output)

    def test_oom_pressure_without_kill_evidence_does_not_retry(self):
        status, calls, output = self.run_build(FIRST_STATUS="1", EVENTS_FILE=str(self.cgroup / "memory.events"),
                                               AFTER_EVENTS="max 2\noom 1\n")
        self.assertEqual(status, 1)
        self.assertEqual(len(calls), 1)
        self.assertIn("phase=default point=after cg=v2 cg_read=partial", output)
        self.assertIn("build_exit=1 cgroup_limit_hits=yes cgroup_oom_pressure=yes cgroup_oom_kill_observed=unknown",
                      output)

    def test_kill_counter_increase_without_oom_pressure_does_not_retry(self):
        status, calls, output = self.run_build(FIRST_STATUS="1", EVENTS_FILE=str(self.cgroup / "memory.events"),
                                               AFTER_EVENTS="max 1\noom 0\noom_kill 1\n")
        self.assertEqual(status, 1)
        self.assertEqual(len(calls), 1)
        self.assertIn("build_exit=1 cgroup_limit_hits=no cgroup_oom_pressure=no cgroup_oom_kill_observed=yes", output)

    def test_untrusted_or_missing_wrapper_log_is_not_heap_evidence(self):
        cwd = Path.cwd()
        self.addCleanup(os.chdir, cwd)
        os.chdir(self.root)
        path = self.root / diag.LOGS / "gradle-default.log"
        self.assertEqual(diag.java_heap_error_marker(path, diag.GRADLE[0]), "unknown")
        self.put(path, "raw secret (full log: ../../private.log)\n")
        self.assertEqual(diag.java_heap_error_marker(path, diag.GRADLE[0]), "unknown")
        gradle_log = "build/logs/20261218-000000-_ddprof-stresstest_chaosJar.log"
        self.put(path, f"wrapper output (full log: {gradle_log})\n")
        self.assertEqual(diag.java_heap_error_marker(path, diag.GRADLE[0]), "unknown")
        self.put(gradle_log, "")
        self.assertEqual(diag.java_heap_error_marker(path, diag.GRADLE[0]), "unknown")
        self.put(gradle_log, b"x" * (64 * 1024 - 4) + b"Java heap space\n")
        self.assertEqual(diag.java_heap_error_marker(path, diag.GRADLE[0]), "yes")

    def test_retry_failure_is_terminal(self):
        status, calls, output = self.run_build(FIRST_STATUS="1", RETRY_STATUS="6")
        self.assertEqual(status, 6)
        self.assertEqual(len(calls), 2)
        self.assertIn("phase=heap2g_kotlin1g build_exit=6", output)

    def test_success_without_jar_does_not_retry(self):
        status, calls, output = self.run_build(NO_JAR="1")
        self.assertEqual(status, 1)
        self.assertEqual(len(calls), 1)
        self.assertIn("exited 0 without producing chaos.jar", output)

    def test_cancelled_driver_forwards_signal_and_does_not_retry(self):
        self.executable("gradlew", """#!/usr/bin/env bash
trap 'touch terminated; exit 143' TERM
touch started
for ((i=0; i<200; ++i)); do sleep 0.05; done
""")
        with subprocess.Popen([sys.executable, str(SCRIPTS / "zing_memory_diag.py")], cwd=self.root,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as driver:
            try:
                deadline = time.monotonic() + 8
                while not (self.root / "started").exists() and driver.poll() is None and time.monotonic() < deadline:
                    time.sleep(0.02)
                self.assertTrue((self.root / "started").exists(), "Gradle fixture did not start")
                driver.send_signal(signal.SIGTERM)
                output, _ = driver.communicate(timeout=8)
            finally:
                if driver.poll() is None:
                    driver.kill()
            self.assertEqual(driver.returncode, 143, output)
        deadline = time.monotonic() + 2
        while not (self.root / "terminated").exists() and time.monotonic() < deadline:
            time.sleep(0.02)
        self.assertTrue((self.root / "terminated").exists(), "Gradle fixture did not receive TERM")
        self.assertNotIn("phase=heap2g_kotlin1g", output)


class PipelineTest(FixtureTest):
    def setUp(self):
        super().setUp()
        self.config = yaml.safe_load((ROOT / ".gitlab-ci.yml").read_text())
        self.job = self.config["zing-memory-diag-amd64"]

    def test_pipeline_has_one_push_job_and_reuses_pr_image_and_limits(self):
        self.assertEqual(self.config["workflow"]["rules"], [
            {"if": '$CI_COMMIT_BRANCH == "paul.fournillon/prof-17117-zing-memory-diag" && $CI_PIPELINE_SOURCE == "push"'},
            {"when": "never"},
        ])
        self.assertEqual(self.config["include"], [{"local": ".gitlab/benchmarks/images.yml"}])
        included = yaml.safe_load((ROOT / self.config["include"][0]["local"]).read_text())
        jobs = (included.keys() | self.config.keys()) - {"include", "workflow", "variables", "stages"}
        self.assertEqual(jobs, {"zing-memory-diag-amd64"})
        pr = yaml.safe_load((SCRIPTS / "pr-child.gitlab-ci.yml").read_text())
        self.assertEqual(self.job["image"], pr["reliability-chaos-amd64"]["image"])
        self.assertEqual(self.job["tags"], pr["reliability-chaos-amd64"]["tags"])
        for key, value in self.job["variables"].items():
            self.assertEqual(value, pr[".reliability_chaos_pr_job"]["variables"][key])
        self.assertEqual(set(self.job["variables"]), {"KUBERNETES_MEMORY_LIMIT", "KUBERNETES_POD_ANNOTATIONS_ZING_NO_PROXY"})
        self.assertEqual(self.job["stage"], self.config["stages"][0])
        self.assertEqual(self.job["timeout"], "20m")
        self.assertEqual(self.job["retry"], 0)
        self.assertNotIn("artifacts", self.job)
        self.assertNotIn("default", self.config)
        self.assertNotIn("default", included)
        self.assertEqual(set(self.job), {"stage", "tags", "image", "timeout", "retry", "variables", "script"})

    def test_preflight_launches_build_only_for_pinned_zing(self):
        self.executable("utils/install-zing.sh", """#!/usr/bin/env bash
[[ "$*" == "--version=21 --dest=/opt/jdk-21-zing" ]] || exit 9
printf 'PRIVATE_INSTALL_STDERR\n' >&2
[[ -z "${INSTALL_FAIL:-}" ]] || exit 1
printf '%s/zing\n' "$PWD"
""")
        self.executable("zing/bin/java", """#!/usr/bin/env bash
[[ "$*" == -version ]] || exit 9
printf 'PRIVATE_JAVA_LAUNCHER_STDOUT\n'
printf 'PRIVATE_JAVA_LAUNCHER_STDERR\n' >&2
[[ -z "${JAVA_FAIL:-}" ]] || exit 1
if [[ -n "${_JAVA_OPTIONS:-}" ]]; then printf 'Picked up _JAVA_OPTIONS: %s\n' "$_JAVA_OPTIONS" >&2; fi
printf 'openjdk version "%s"\n%s\n' "${VERSION:-21.0.9.0.101}" "${VENDOR:-Zing 64-Bit Tiered VM}" >&2
""")
        self.executable("bin/python3", """#!/usr/bin/env bash
[[ "$*" == .gitlab/reliability/zing_memory_diag.py && "$JAVA_HOME" == "$PWD/zing" ]] || exit 9
[[ "$(command -v java)" == "$PWD/zing/bin/java" ]] || exit 9
touch build-ran
""")
        for updates, succeed in [({"INSTALL_FAIL": "1"}, False), ({"JAVA_FAIL": "1"}, False),
                                 ({"VERSION": "17.0.17"}, False),
                                 ({"VENDOR": "OpenJDK Server VM", "_JAVA_OPTIONS": "-Dtest=Zing PRIVATE"}, False),
                                 ({"_JAVA_OPTIONS": "PRIVATE"}, True)]:
            with self.subTest(updates=updates):
                env = {"PATH": f"{self.root}/bin:/usr/bin:/bin", **updates}
                run = subprocess.run(["bash", "-x", "-c", self.job["script"][0]], cwd=self.root,
                                     env=env, capture_output=True, text=True, timeout=5)
                self.assertEqual(run.returncode, 0 if succeed else 1, run.stdout + run.stderr)
                self.assertEqual((self.root / "build-ran").exists(), succeed)
                self.assertNotIn("PRIVATE", run.stdout + run.stderr)
                self.assertIn("PRIVATE_INSTALL_STDERR", (self.root / diag.LOGS / "install.log").read_text())
                if not updates.get("INSTALL_FAIL"):
                    version_log = (self.root / diag.LOGS / "java-version.log").read_text()
                    self.assertIn("PRIVATE_JAVA_LAUNCHER_STDOUT", version_log)
                    self.assertIn("PRIVATE_JAVA_LAUNCHER_STDERR", version_log)
                if succeed:
                    self.assertIn("pre-build profiler/tracer downloads", run.stdout)
                    self.assertIn("_JAVA_OPTIONS is present", run.stdout)
                    self.assertIn("GitLab runner termination reason", run.stdout)
                else:
                    self.assertIn("no Gradle build evidence", run.stderr)


if __name__ == "__main__":
    unittest.main()
