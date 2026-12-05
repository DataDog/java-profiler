#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Hermetic tests of the ground-truth harness: scenario planning, the check table, the dependency fetch and
the argument handling of run.sh. Run: python3 -I -m unittest discover -s utils/cpa-ground-truth/tests
"""
import hashlib
import os
import stat
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, ROOT)

import check_table  # noqa: E402
import plan  # noqa: E402


def write(path, text, mode=None):
    with open(path, "w") as f:
        f.write(text)
    if mode:
        os.chmod(path, mode)


class PlanTest(unittest.TestCase):
    def test_platform_scenarios_share_one_run(self):
        self.assertEqual(
            [("plat", "S1,S2,S3,S4", "gt.GroundTruth", "core", "", "std", "S1,S2,S3,S4")],
            plan.plan("S1,S2,S3,S4"))

    def test_a_subset_runs_only_the_chosen_scenarios(self):
        self.assertEqual("S2,S4", plan.plan("s2, s4")[0][1])

    def test_virtual_thread_scenarios_group_apart_from_s7(self):
        runs = {r[0]: r for r in plan.plan("S5,S6,S7,S8")}
        self.assertEqual("S5,S6,S8", runs["vt"][1])
        self.assertIn("parallelism=2", runs["s7"][4])
        self.assertNotIn("parallelism", runs["vt"][4])

    def test_s13_and_s13v_always_run_together_with_the_park_hook(self):
        for asked in ("S13", "S13V"):
            run = plan.plan(asked)[0]
            self.assertEqual("S13,S13V", run[1])
            self.assertEqual("S13,S13V", run[6])
            self.assertIn("-Ddd.profiling.cpa.park.edges=true", run[4])

    def test_apps_with_their_own_main_class_take_their_libraries(self):
        runs = {r[0]: r for r in plan.plan("S10,S11,S12,S12T,S12R")}
        self.assertEqual(("gt.GroundTruthGrpc", "core,grpc", "S10"), (runs["s10"][2], runs["s10"][3], runs["s10"][6]))
        self.assertEqual(("gt.GroundTruthNetty", "core,netty"), (runs["s11"][2], runs["s11"][3]))
        self.assertEqual("", runs["s12"][6], "the S12 main class takes no scenario")
        self.assertIn("-Ddd.profiling.cpa.budget=2000 ", runs["s12t"][4])
        self.assertIn("budget.extra.rate=0", runs["s12t"][4])
        self.assertNotIn("cpa.budget=", runs["s12"][4], "the complete mode keeps the agent's budget")
        self.assertEqual("trunc-truncated", runs["s12t"][5])
        self.assertIn("grpc-server.enabled=false", runs["s12r"][4])

    def test_unknown_or_empty_scenarios_are_refused(self):
        with self.assertRaisesRegex(ValueError, "unknown scenario S99"):
            plan.plan("S1,S99")
        with self.assertRaisesRegex(ValueError, "no scenario"):
            plan.plan(" , ")
        self.assertEqual(2, plan.main(["plan.py", "S99"]))


class CheckTableTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.out = self.tmp.name
        os.mkdir(os.path.join(self.out, "plat"))

    def tearDown(self):
        self.tmp.cleanup()

    def verify(self, text, name="verify.txt"):
        write(os.path.join(self.out, "plat", name), text)

    def rows(self, spec="plat=verify.txt"):
        return check_table.build(self.out, [spec])

    def test_all_passed_is_exit_0(self):
        self.verify("noise\n[PASSED] cp covers root 38/38\n[PASSED] queue 12/12\n")
        rows = self.rows()
        self.assertEqual([("plat", "PASSED", "cp covers root 38/38"), ("plat", "PASSED", "queue 12/12")], rows)
        self.assertEqual(0, check_table.verdict(rows))

    def test_a_failed_check_is_exit_1_even_next_to_inconclusive_ones(self):
        self.verify("[PASSED] a\n[INCONCLUSIVE] b\n[FAILED] c\n")
        self.assertEqual(1, check_table.verdict(self.rows()))

    def test_inconclusive_or_blocked_without_a_failure_is_exit_3(self):
        self.verify("[PASSED] a\n[INCONCLUSIVE] b\n")
        self.assertEqual(3, check_table.verdict(self.rows()))
        self.verify("[PASSED] a\n[BLOCKED] b\n")
        self.assertEqual(3, check_table.verdict(self.rows()))

    def test_a_missing_verdict_file_is_blocked_never_passed(self):
        rows = self.rows("plat=verify-grpc.txt")
        self.assertEqual([("plat", "BLOCKED", "no verify-grpc.txt was written")], rows)
        self.assertEqual(3, check_table.verdict(rows))

    def test_a_file_without_check_lines_is_blocked(self):
        self.verify("Traceback (most recent call last):\n")
        self.assertEqual([("plat", "BLOCKED", "verify.txt holds no check line")], self.rows())

    def test_info_lines_are_listed_but_never_decide_the_verdict(self):
        self.verify("[PASSED] a\n[INFO] flaw: 4/1034 samples\n")
        rows = self.rows()
        self.assertEqual(("plat", "INFO", "flaw: 4/1034 samples"), rows[1])
        self.assertEqual(0, check_table.verdict(rows))
        self.assertIn("(1 checks, 1 info lines)", check_table.render(rows))

    def test_a_file_with_only_info_lines_is_blocked(self):
        self.verify("[INFO] note\n")
        rows = self.rows()
        self.assertIn(("plat", "BLOCKED", "verify.txt holds no check line"), rows)
        self.assertEqual(3, check_table.verdict(rows))

    def test_no_rows_is_not_a_pass(self):
        self.assertEqual(3, check_table.verdict([]))

    def test_the_table_counts_every_state(self):
        text = check_table.render([("plat", "PASSED", "a"), ("plat", "FAILED", "b"), ("plat", "BLOCKED", "c")])
        self.assertIn("TOTAL passed 1  failed 1  inconclusive 0  blocked 1  (3 checks, 0 info lines)", text)
        self.assertIn("plat   FAILED       b", text)


class FetchDepsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        t = self.tmp.name
        self.repo = os.path.join(t, "repo")
        os.makedirs(os.path.join(self.repo, "g", "a", "1"))
        self.jar = os.path.join(self.repo, "g", "a", "1", "a-1.jar")
        with open(self.jar, "wb") as f:
            f.write(b"jar bytes")
        self.sha = hashlib.sha256(b"jar bytes").hexdigest()
        self.script_dir = os.path.join(t, "s")
        os.mkdir(self.script_dir)
        with open(os.path.join(ROOT, "fetch-deps.sh")) as f:
            write(os.path.join(self.script_dir, "fetch-deps.sh"), f.read(), 0o755)
        self.lib = os.path.join(t, "lib")

    def tearDown(self):
        self.tmp.cleanup()

    def fetch(self, pinned, group="core"):
        write(os.path.join(self.script_dir, "deps.txt"), "core g/a/1/a-1.jar %s\n" % pinned)
        return subprocess.run(["bash", os.path.join(self.script_dir, "fetch-deps.sh"), group, self.lib],
                              env=dict(os.environ, MAVEN_BASE="file://" + self.repo), capture_output=True, text=True)

    def test_a_jar_with_the_pinned_sha256_is_installed(self):
        res = self.fetch(self.sha)
        self.assertEqual(0, res.returncode, res.stderr)
        self.assertTrue(os.path.isfile(os.path.join(self.lib, "a-1.jar")))

    def test_a_different_sha256_is_refused_and_leaves_no_jar(self):
        res = self.fetch("0" * 64)
        self.assertEqual(3, res.returncode)
        self.assertIn("sha256 mismatch", res.stderr)
        self.assertFalse(os.path.exists(os.path.join(self.lib, "a-1.jar")))

    def test_a_tampered_jar_already_in_place_is_replaced(self):
        self.assertEqual(0, self.fetch(self.sha).returncode)
        write(os.path.join(self.lib, "a-1.jar"), "tampered")
        self.assertEqual(0, self.fetch(self.sha).returncode)
        with open(os.path.join(self.lib, "a-1.jar"), "rb") as f:
            self.assertEqual(b"jar bytes", f.read())

    def test_an_unknown_group_is_an_error(self):
        self.assertEqual(2, self.fetch(self.sha, group="nope").returncode)

    def test_every_pinned_dependency_is_a_central_path_with_a_sha256(self):
        with open(os.path.join(ROOT, "deps.txt")) as f:
            for line in f:
                group, path, sha = line.split()
                self.assertIn(group, ("core", "grpc", "netty"))
                self.assertTrue(path.endswith(".jar"))
                self.assertEqual(64, len(sha), line)


class RunScriptTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        t = self.tmp.name
        self.jdk = os.path.join(t, "jdk")
        os.makedirs(os.path.join(self.jdk, "bin"))
        write(os.path.join(self.jdk, "bin", "java"), "#!/bin/sh\necho 'openjdk version \"99\"' >&2\n", 0o755)
        write(os.path.join(self.jdk, "bin", "javac"), "#!/bin/sh\nexit 0\n", 0o755)
        self.agent = os.path.join(t, "agent.jar")
        self.analyzer = os.path.join(t, "analyzer.jar")
        write(self.agent, "agent")
        write(self.analyzer, "analyzer")
        self.out = os.path.join(t, "out")
        self.runner = os.path.join(t, "cpa-backend-runner")
        write(self.runner, "#!/bin/sh\nexit 0\n", 0o755)

    def tearDown(self):
        self.tmp.cleanup()

    def run_sh(self, *extra):
        args = ["bash", os.path.join(ROOT, "run.sh"), "--agent", self.agent, "--analyzer", self.analyzer,
                "--jdk", self.jdk, "--out", self.out, "--dry-run", *extra]
        return subprocess.run(args, capture_output=True, text=True)

    def test_dry_run_prints_the_inputs_and_the_plan(self):
        res = self.run_sh("--scenarios", "S1,S13")
        self.assertEqual(0, res.returncode, res.stderr)
        self.assertIn(hashlib.sha256(b"agent").hexdigest(), res.stdout)
        self.assertIn(hashlib.sha256(b"analyzer").hexdigest(), res.stdout)
        self.assertIn("plat|S1|gt.GroundTruth|core||std|S1", res.stdout)
        self.assertIn("s13|S13,S13V|", res.stdout)
        self.assertFalse(os.path.exists(self.out), "a dry run writes nothing")

    def test_a_wrong_agent_sha256_is_refused(self):
        res = self.run_sh("--agent-sha256", "0" * 64)
        self.assertEqual(2, res.returncode)
        self.assertIn("agent sha256 is", res.stderr)

    def test_the_right_agent_sha256_is_accepted(self):
        self.assertEqual(0, self.run_sh("--agent-sha256", hashlib.sha256(b"agent").hexdigest()).returncode)

    def test_a_wrong_analyzer_sha256_is_refused(self):
        self.assertEqual(2, self.run_sh("--analyzer-sha256", "0" * 64).returncode)

    def test_an_unknown_scenario_is_refused(self):
        res = self.run_sh("--scenarios", "S99")
        self.assertEqual(2, res.returncode)
        self.assertIn("unknown scenario", res.stderr)

    def test_an_existing_out_dir_is_refused(self):
        os.mkdir(self.out)
        res = self.run_sh()
        self.assertEqual(2, res.returncode)
        self.assertIn("out dir exists", res.stderr)

    def test_a_missing_agent_is_refused(self):
        os.remove(self.agent)
        self.assertEqual(2, self.run_sh().returncode)

    def test_s9_is_scored_by_the_backend_runner_by_default_and_needs_it(self):
        res = self.run_sh("--scenarios", "S9")
        self.assertEqual(2, res.returncode)
        self.assertIn("--backend-runner: no such file", res.stderr)

    def test_s9_with_the_runner_prints_its_sha256(self):
        res = self.run_sh("--scenarios", "S9", "--backend-runner", self.runner)
        self.assertEqual(0, res.returncode, res.stderr)
        self.assertIn("S9 scored by the backend runner " + self.runner, res.stdout)
        self.assertIn(hashlib.sha256(b"#!/bin/sh\nexit 0\n").hexdigest(), res.stdout)

    def test_a_wrong_runner_sha256_is_refused(self):
        res = self.run_sh("--scenarios", "S9", "--backend-runner", self.runner, "--runner-sha256", "0" * 64)
        self.assertEqual(2, res.returncode)
        self.assertIn("runner sha256 is", res.stderr)

    def test_the_standalone_choice_keeps_the_jar_and_needs_no_runner(self):
        res = self.run_sh("--scenarios", "S9", "--s9-analyzer", "standalone")
        self.assertEqual(0, res.returncode, res.stderr)
        self.assertIn("S9 scored by the standalone analyzer", res.stdout)

    def test_an_unknown_s9_analyzer_is_refused(self):
        res = self.run_sh("--scenarios", "S9", "--s9-analyzer", "oracle")
        self.assertEqual(2, res.returncode)
        self.assertIn("is not backend or standalone", res.stderr)

    def test_scenarios_other_than_s9_need_no_runner(self):
        res = self.run_sh("--scenarios", "S1,S10,S13")
        self.assertEqual(0, res.returncode, res.stderr)
        self.assertIn("S9 scored by the standalone analyzer", res.stdout)


class S9ReportTest(unittest.TestCase):
    """tools/s9-report.sh with a stub java and a stub runner that log their arguments."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        t = self.tmp.name
        self.run_dir = os.path.join(t, "run")
        os.makedirs(os.path.join(self.run_dir, "jfr"))
        write(os.path.join(self.run_dir, "jfr", "a.jfr"), "x")
        write(os.path.join(self.run_dir, "truth.jsonl"),
              '{"type":"clock","label":"start","epochNs":2000000000000,"nanoTime":1000000000}\n'
              '{"type":"request","phase":"measure","rootStartNs":1500000000}\n'
              '{"type":"request","phase":"measure","rootStartNs":2500000000}\n'
              '{"type":"request","phase":"warmup","rootStartNs":9}\n')
        self.log = os.path.join(t, "calls.log")
        self.bin = os.path.join(t, "bin")
        os.makedirs(self.bin)
        write(os.path.join(self.bin, "java"), "#!/bin/sh\necho \"java $@\" >> %s\n" % self.log, 0o755)
        self.runner = os.path.join(t, "runner")
        write(self.runner, "#!/bin/sh\necho \"runner JAVA=$JAVA $@\" >> %s\n" % self.log, 0o755)

    def tearDown(self):
        self.tmp.cleanup()

    def report(self, mode):
        return subprocess.run(["bash", os.path.join(ROOT, "tools", "s9-report.sh"), self.run_dir, mode],
                              env=dict(os.environ, AJBIN=self.bin, RJBIN=self.bin, ANALYZER="/x/analyzer.jar",
                                       RUNNER=self.runner), capture_output=True, text=True)

    def calls(self):
        with open(self.log) as f:
            return f.read().splitlines()

    def test_backend_calls_the_runner_over_the_measure_window_with_600_s_anchors(self):
        res = self.report("backend")
        self.assertEqual(0, res.returncode, res.stderr)
        (call,) = self.calls()
        self.assertTrue(call.startswith("runner JAVA=%s/java report jfr/a.jfr" % self.bin), call)
        self.assertIn("--from 2000500 --to 2001500", call)
        self.assertIn("--max-traces 100000", call)
        self.assertTrue(call.endswith("--anchor-ttl-seconds 600"), call)
        self.assertIn("--from 2000500 --to 2001500", open(os.path.join(self.run_dir, "window.txt")).read())

    def test_standalone_runs_the_jar_without_the_anchor_option(self):
        res = self.report("standalone")
        self.assertEqual(0, res.returncode, res.stderr)
        (call,) = self.calls()
        self.assertTrue(call.startswith("java -jar /x/analyzer.jar report jfr/a.jfr"), call)
        self.assertNotIn("anchor-ttl", call)
        self.assertIn("--from 2000500 --to 2001500", call)

    def test_an_unknown_mode_is_refused_and_runs_nothing(self):
        res = self.report("oracle")
        self.assertEqual(2, res.returncode)
        self.assertIn("unknown mode oracle", res.stderr)
        self.assertFalse(os.path.exists(self.log))


class BuildOnlyTest(unittest.TestCase):
    """run.sh --build-only with a stub javac and a file:// repository: fetch, then build, then stop."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        t = self.tmp.name
        self.harness = os.path.join(t, "h")
        for name in ("run.sh", "plan.py", "check_table.py", "fetch-deps.sh"):
            os.makedirs(self.harness, exist_ok=True)
            with open(os.path.join(ROOT, name)) as f:
                write(os.path.join(self.harness, name), f.read(), 0o755)
        os.makedirs(os.path.join(self.harness, "src", "core", "gt"))
        write(os.path.join(self.harness, "src", "core", "gt", "A.java"), "class A {}\n")
        repo = os.path.join(t, "repo", "g", "a", "1")
        os.makedirs(repo)
        with open(os.path.join(repo, "a-1.jar"), "wb") as f:
            f.write(b"jar bytes")
        write(os.path.join(self.harness, "deps.txt"),
              "core g/a/1/a-1.jar %s\n" % hashlib.sha256(b"jar bytes").hexdigest())
        self.javac_log = os.path.join(t, "javac.log")
        self.jdk = os.path.join(t, "jdk")
        os.makedirs(os.path.join(self.jdk, "bin"))
        write(os.path.join(self.jdk, "bin", "java"), "#!/bin/sh\necho 'openjdk version \"99\"' >&2\n", 0o755)
        write(os.path.join(self.jdk, "bin", "javac"), "#!/bin/sh\necho \"$@\" >> %s\n" % self.javac_log, 0o755)
        self.agent = os.path.join(t, "agent.jar")
        self.analyzer = os.path.join(t, "analyzer.jar")
        write(self.agent, "agent")
        write(self.analyzer, "analyzer")
        self.work = os.path.join(t, "work")
        self.repo_url = "file://" + os.path.join(t, "repo")

    def tearDown(self):
        self.tmp.cleanup()

    def build(self):
        return subprocess.run(
            ["bash", os.path.join(self.harness, "run.sh"), "--agent", self.agent, "--analyzer", self.analyzer,
             "--jdk", self.jdk, "--scenarios", "S1", "--work", self.work, "--build-only"],
            env=dict(os.environ, MAVEN_BASE=self.repo_url), capture_output=True, text=True)

    def test_build_only_fetches_the_jars_compiles_for_release_21_and_runs_nothing(self):
        res = self.build()
        self.assertEqual(0, res.returncode, res.stderr)
        self.assertIn("built the apps of: plat", res.stdout)
        self.assertTrue(os.path.isfile(os.path.join(self.work, "lib", "core", "a-1.jar")))
        with open(self.javac_log) as f:
            line = f.read()
        self.assertIn("--release 21", line)
        self.assertIn(os.path.join(self.work, "lib", "core", "*"), line)
        self.assertFalse(os.path.exists(os.path.join(self.work, "out")), "no app was started")

    def test_a_failing_compile_stops_the_run_with_exit_2(self):
        write(os.path.join(self.jdk, "bin", "javac"), "#!/bin/sh\nexit 1\n", 0o755)
        res = self.build()
        self.assertEqual(2, res.returncode)
        self.assertIn("build of core failed", res.stderr)


if __name__ == "__main__":
    unittest.main()
