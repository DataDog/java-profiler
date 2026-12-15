# Copyright 2026, Datadog, Inc.
"""Check the S3 command sandbox with synthetic directories and a canary credential."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

SANDBOX = Path(__file__).resolve().parent / "s3-sandbox.sh"


def bubblewrap_works():
    if not shutil.which("bwrap"):
        return False
    return subprocess.run(["bwrap", "--unshare-all", "--ro-bind", "/", "/", "true"],
                          capture_output=True).returncode == 0


@unittest.skipUnless(bubblewrap_works(), "needs a Linux host where unprivileged Bubblewrap can unshare")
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
        run = self.run_sandbox("true", S3_JDK=str(clone))
        self.assertEqual(run.returncode, 2)
        self.assertIn("S3_JDK must be an absolute JDK", run.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
