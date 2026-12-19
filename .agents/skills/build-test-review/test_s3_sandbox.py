# Copyright 2026, Datadog, Inc.
"""Check the S3 command sandbox and its Pi extension with synthetic directories and a canary credential."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

SANDBOX = Path(__file__).resolve().parent / "s3-sandbox.sh"
EXTENSION = SANDBOX.with_suffix(".ts")
# Under CI these tests never skip: CI installs Bubblewrap and Node.js, so a missing tool fails them.
REQUIRED = bool(os.environ.get("CI"))


def bubblewrap_works():
    if not shutil.which("bwrap"):
        return False
    return subprocess.run(["bwrap", "--unshare-all", "--ro-bind", "/", "/", "true"],
                          capture_output=True).returncode == 0


def node_strips_types():
    return bool(shutil.which("node")) and subprocess.run(
        ["node", "--experimental-strip-types", "--no-warnings", "-e", ""], capture_output=True).returncode == 0


@unittest.skipUnless(REQUIRED or bubblewrap_works(), "needs a Linux host where unprivileged Bubblewrap can unshare")
class SandboxTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        root = Path(scratch.name).resolve()
        self.dirs = {name: root / name.lower() for name in ("S3_CLONE", "S3_EXECUTION", "S3_SCRATCH", "S3_HELPER")}
        for path in self.dirs.values():
            path.mkdir()
        (self.dirs["S3_CLONE"] / "README.md").write_text("Candidate\n")
        (self.dirs["S3_HELPER"] / "helper.txt").write_text("Trusted helper\n")
        self.agent = root / "agent"
        self.agent.mkdir()
        (self.agent / "auth.json").write_text("{\"token\": \"canary\"}\n")

    def run_sandbox(self, command, **overrides):
        env = dict(PATH="/usr/bin:/bin", S3_CANARY_TOKEN="canary", PI_CODING_AGENT_DIR=str(self.agent),
                   **{name: str(path) for name, path in self.dirs.items()})
        env.update(overrides)
        return subprocess.run([str(SANDBOX), command], env=env, capture_output=True, text=True)

    def assert_sandboxed(self, command):
        run = self.run_sandbox(command)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_command_runs_in_the_read_only_clone(self):
        clone = self.dirs["S3_CLONE"]
        self.assert_sandboxed(f'test "$PWD" = {clone} && grep -qx Candidate README.md')
        self.assert_sandboxed(f"! touch {clone}/new && ! touch {self.dirs['S3_HELPER']}/new")
        self.assertFalse((clone / "new").exists())

    def test_outputs_go_to_the_execution_copy_and_scratch(self):
        self.assert_sandboxed(f"touch {self.dirs['S3_EXECUTION']}/out && touch \"$GRADLE_USER_HOME/out\" \"$TMPDIR/out\" /tmp/private")
        self.assertTrue((self.dirs["S3_EXECUTION"] / "out").exists())
        self.assertTrue((self.dirs["S3_SCRATCH"] / "gradle-home/out").exists())
        self.assertTrue((self.dirs["S3_SCRATCH"] / "tmp/out").exists())

    def test_caller_credentials_environment_and_network_are_absent(self):
        self.assert_sandboxed(f'test -z "${{S3_CANARY_TOKEN-}}${{PI_CODING_AGENT_DIR-}}" && test ! -e {self.agent}')
        self.assert_sandboxed(f'test ! -e {Path.home()} || test -z "$(ls -A {Path.home()})"')
        self.assert_sandboxed("test \"$(grep -c : /proc/net/dev)\" = 1 && grep -q '^ *lo:' /proc/net/dev")

    def test_rejects_unverified_mounts_before_launch(self):
        clone = self.dirs["S3_CLONE"]
        link = clone.parent / "clone-link"
        link.symlink_to(clone)
        for name, value in (("S3_CLONE", "relative"), ("S3_CLONE", str(link)), ("S3_SCRATCH", ""),
                            ("S3_HELPER", str(clone / "missing"))):
            with self.subTest(name=name, value=value):
                run = self.run_sandbox("true", **{name: value})
                self.assertEqual(run.returncode, 2)
                self.assertIn(f"{name} must name an existing literal absolute directory", run.stderr)
        run = self.run_sandbox("true", S3_JDK=str(self.agent))
        self.assertEqual(run.returncode, 2)
        self.assertIn("S3_JDK must be an absolute JDK", run.stderr)

    def fake_jdk(self, parent):
        jdk = parent / "jdk"
        (jdk / "bin").mkdir(parents=True)
        (jdk / "bin/java").write_text("#!/bin/sh\necho fake-java\n")
        (jdk / "bin/java").chmod(0o755)
        return jdk

    def test_jdk_must_be_a_literal_path(self):
        jdk = self.fake_jdk(self.agent.parent)
        run = self.run_sandbox(f'test "$JAVA_HOME" = {jdk} && test "$(java)" = fake-java', S3_JDK=str(jdk))
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        link = jdk.parent / "jdk-link"
        link.symlink_to(jdk)
        run = self.run_sandbox("true", S3_JDK=str(link))
        self.assertEqual(run.returncode, 2)
        self.assertIn("S3_JDK must name an existing literal absolute directory", run.stderr)

    def test_rejects_nested_mounts_before_writing(self):
        clone, root = self.dirs["S3_CLONE"], self.agent.parent
        (clone / "scratch").mkdir()
        sibling = root / f"{clone.name}2"
        sibling.mkdir()
        self.assert_sandboxed("true")
        self.assertEqual(self.run_sandbox("true", S3_EXECUTION=str(sibling)).returncode, 0)
        for overrides, pair in (({"S3_SCRATCH": str(clone / "scratch")}, "S3_CLONE and S3_SCRATCH"),
                                ({"S3_EXECUTION": str(root)}, "S3_EXECUTION and S3_CLONE"),
                                ({"S3_HELPER": str(clone)}, "S3_CLONE and S3_HELPER"),
                                ({"S3_JDK": str(self.fake_jdk(self.dirs["S3_EXECUTION"]))},
                                 "S3_EXECUTION and S3_JDK")):
            with self.subTest(pair=pair):
                run = self.run_sandbox("true", **overrides)
                self.assertEqual(run.returncode, 2)
                self.assertIn(f"{pair} must be disjoint directories", run.stderr)
        self.assertFalse((clone / "scratch/home").exists())


DRIVER = """
import { pathToFileURL } from "node:url";
const [extension, cwd, command] = process.argv.slice(2);
const { default: register } = await import(pathToFileURL(extension).href);
let tool;
try {
  register({ registerTool: (definition) => { tool = definition; }, on() {} });
} catch (error) {
  console.log(JSON.stringify({ error: error.message }));
  process.exit(0);
}
let output = "";
try {
  const result = await tool.options.operations.exec(command, cwd, { onData: (data) => { output += data; } });
  console.log(JSON.stringify({ result, output }));
} catch (error) {
  console.log(JSON.stringify({ rejected: error.message }));
}
"""


@unittest.skipUnless(REQUIRED or node_strips_types(), "needs Node.js 22.6 or newer (--experimental-strip-types)")
class ExtensionTests(unittest.TestCase):
    """Load s3-sandbox.ts against a stub Pi package, with a stub s3-sandbox.sh that records each launch."""

    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name).resolve()
        self.extension = self.root / "extension"
        package = self.extension / "node_modules/@earendil-works/pi-coding-agent"
        package.mkdir(parents=True)
        (package / "package.json").write_text(json.dumps(
            {"name": "@earendil-works/pi-coding-agent", "type": "module", "exports": "./index.mjs"}))
        (package / "index.mjs").write_text(
            "export function createBashToolDefinition(cwd, options) { return { name: 'bash', cwd, options }; }\n")
        (self.extension / "package.json").write_text(json.dumps({"type": "module"}))
        shutil.copy(EXTENSION, self.extension)
        stub = self.extension / "s3-sandbox.sh"
        stub.write_text('#!/bin/bash\necho "ran $1"\ntouch "$S3_SCRATCH/launched"\nexit 3\n')
        stub.chmod(0o755)
        (self.root / "driver.mjs").write_text(DRIVER)
        self.clone, self.scratch = self.root / "clone", self.root / "scratch"
        self.clone.mkdir()
        self.scratch.mkdir()
        self.evidence = self.root / "evidence.jsonl"
        self.env = dict(PATH=os.environ["PATH"], S3_CLONE=str(self.clone), S3_SCRATCH=str(self.scratch),
                        S3_EVIDENCE=str(self.evidence))

    def drive(self, cwd, env=None):
        run = subprocess.run(["node", "--experimental-strip-types", "--no-warnings", str(self.root / "driver.mjs"),
                              str(self.extension / "s3-sandbox.ts"), str(cwd), "echo hi"],
                             env=env or self.env, capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stderr)
        return json.loads(run.stdout)

    def records(self):
        if not self.evidence.exists():
            return []
        return [json.loads(line)["event"] for line in self.evidence.read_text().splitlines()]

    def test_runs_the_sandbox_from_the_issued_clone(self):
        self.assertEqual(self.drive(self.clone), {"result": {"exitCode": 3}, "output": "ran echo hi\n"})
        self.assertTrue((self.scratch / "launched").exists())
        self.assertEqual(self.records(), ["launch", "exit"])

    def test_rejects_another_cwd_without_launching(self):
        result = self.drive(self.root)
        self.assertIn(f"expected cwd {self.clone}; no process launched", result["rejected"])
        self.assertFalse((self.scratch / "launched").exists())
        self.assertEqual(self.records(), [])

    def test_requires_the_clone_and_evidence_paths(self):
        for name in ("S3_CLONE", "S3_EVIDENCE"):
            with self.subTest(name=name):
                env = {key: value for key, value in self.env.items() if key != name}
                self.assertEqual(self.drive(self.clone, env),
                                 {"error": "s3-sandbox: set S3_CLONE and S3_EVIDENCE before launching Pi"})


if __name__ == "__main__":
    unittest.main(verbosity=2)
