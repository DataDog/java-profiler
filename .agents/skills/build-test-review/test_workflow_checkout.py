# Copyright 2026, Datadog, Inc.
"""Exercise checkout guards using only newly created local repositories."""

from contextlib import redirect_stdout
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import workflow_checkout as workflow


class WorkflowCheckoutTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name).resolve()
        self.source = self.root / "source"
        self.source.mkdir()
        self.git(self.source, "init", "-q", "-b", "main")
        (self.source / "README.md").write_text("Baseline\n")
        (self.source / ".gitignore").write_text("/.pi/settings.json\n/.claude/worktrees/\n")
        extension = self.source / ".pi/extensions/example.ts"
        extension.parent.mkdir(parents=True)
        extension.write_text("// fixture startup input\n")
        self.baseline = self.commit(self.source, "Baseline")
        self.git(self.source, "switch", "-c", "policy")
        (self.source / "policy.txt").write_text("Trusted policy\n")
        self.policy = self.commit(self.source, "Trusted policy")
        self.git(self.source, "update-ref", workflow.POLICY_REF, self.policy)
        self.git(self.source, "switch", "-c", "candidate", "main")
        self.git(self.source, "branch", "-D", "policy")
        (self.source / "README.md").write_text("Candidate\n")
        self.head = self.commit(self.source, "Candidate")

    def git(self, path, *args):
        return subprocess.run(
            ["git", "-c", "user.name=Workflow Fixture", "-c", "user.email=fixture@example.com",
             "-c", "commit.gpgsign=false", *args], cwd=path, capture_output=True, text=True, check=True,
        ).stdout.strip()

    def commit(self, path, message):
        self.git(path, "add", "--all")
        self.git(path, "commit", "-m", message)
        return self.git(path, "rev-parse", "HEAD")

    def run_guard(self, cwd, *args, error=None):
        run = subprocess.run([sys.executable, "-I", workflow.__file__, *map(str, args)],
                             cwd=cwd, capture_output=True, text=True)
        if error is None:
            self.assertEqual(run.returncode, 0, run.stderr)
        else:
            self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
            self.assertIn(error, run.stderr)

    def prepare_clone(self, *, fixture=False):
        with patch.object(tempfile, "tempdir", str(self.root)), redirect_stdout(io.StringIO()):
            return workflow.prepare_clone(self.source, self.head, self.policy, fixture=fixture)

    def test_fixture_setup_preserves_source_refs_and_keeps_policy_separate(self):
        before = self.git(self.source, "show-ref")
        clone = self.prepare_clone(fixture=True)
        branch = workflow.FIXTURE_BRANCH
        worktree = clone / ".claude" / "worktrees" / branch
        self.assertEqual(self.git(clone, "rev-parse", workflow.FIXTURE_BASE), self.head)
        self.assertEqual(self.git(clone, "rev-parse", workflow.POLICY_REF), self.policy)
        self.assertNotEqual(self.git(clone, "rev-parse", workflow.POLICY_REF), self.head)
        self.assertEqual(self.git(self.source, "show-ref"), before)
        self.assertEqual(self.git(self.source, "status", "--porcelain"), "")
        self.run_guard(clone, "worktree", worktree, branch, self.head, self.baseline)
        self.run_guard(clone, "worktree", worktree, branch, self.baseline, self.baseline, error="Expected HEAD")
        self.run_guard(clone, "worktree", worktree, "main", self.head, self.baseline, error="Expected branch")
        self.run_guard(clone, "worktree", worktree / ".pi", branch, self.head, self.baseline,
                       error="Not the root")
        symlink = self.root / "worktree-link"
        symlink.symlink_to(worktree)
        self.run_guard(clone, "worktree", symlink, branch, self.head, self.baseline, error="literal canonical")

    def test_fixture_rejects_git_overrides_before_allocating(self):
        for var, value in (("GIT_DIR", str(self.source / ".git")), ("GIT_WORK_TREE", str(self.source)),
                           ("GIT_COMMON_DIR", str(self.source / ".git")), ("GIT_CONFIG_COUNT", "1")):
            with self.subTest(var=var), patch.dict(os.environ, {var: value}):
                with patch.object(tempfile, "mkdtemp") as allocate, self.assertRaisesRegex(ValueError, var):
                    workflow.prepare_clone(self.source, self.head, self.policy, fixture=True)
                allocate.assert_not_called()

    def test_fixture_allocation_failure_does_not_attempt_clone(self):
        with patch.object(tempfile, "mkdtemp", side_effect=OSError("no space")):
            with patch.object(workflow, "git", wraps=workflow.git) as git, self.assertRaisesRegex(OSError, "no space"):
                workflow.prepare_clone(self.source, self.head, self.policy, fixture=True)
        self.assertFalse(any("clone" in call.args[1:] for call in git.call_args_list))

    def test_fixture_verifies_its_destination_before_writing_refs_or_checkout(self):
        real_git = workflow.git

        def redirected_metadata(cwd, *args):
            if args[-1] == "--git-common-dir":
                return str(self.source / ".git")
            return real_git(cwd, *args)

        with patch.object(tempfile, "tempdir", str(self.root)):
            with patch.object(workflow, "git", side_effect=redirected_metadata) as git:
                with self.assertRaisesRegex(ValueError, "metadata does not belong"):
                    workflow.prepare_clone(self.source, self.head, self.policy, fixture=True)
        for command in ("fetch", "update-ref", "switch", "worktree"):
            self.assertFalse(any(command in call.args[1:] for call in git.call_args_list), command)
        self.assertEqual(list(self.root.glob("workflow-fixture-*")), [])

    def test_startup_rejects_local_or_committed_overlays(self):
        clone = self.prepare_clone(fixture=True)
        path = clone / ".claude/worktrees" / workflow.FIXTURE_BRANCH
        args = (path, workflow.FIXTURE_BRANCH, self.head, self.baseline)
        hook = path / ".pi/extensions/example.ts"
        hook.write_text("// changed startup input\n")
        self.run_guard(clone, "worktree", *args, error="not clean")
        self.git(path, "add", str(hook))
        self.run_guard(clone, "worktree", *args, error="not clean")
        changed = self.commit(path, "Change startup input")
        self.run_guard(clone, "worktree", path, workflow.FIXTURE_BRANCH, changed, self.baseline,
                       error="Unexpected project startup files")
        self.git(path, "switch", "--detach", self.head)
        self.git(path, "switch", "-c", "clean")
        for name, error in ((".pi/settings.json", "Unexpected project startup files"),
                            (".mcp.json", "not clean")):
            overlay = path / name
            overlay.write_text("{}\n")
            self.run_guard(clone, "worktree", path, "clean", self.head, self.baseline, error=error)
            overlay.unlink()
        for flag in ("--assume-unchanged", "--skip-worktree"):
            self.git(path, "update-index", flag, str(hook))
            self.run_guard(clone, "worktree", path, "clean", self.head, self.baseline, error="index flags")
            self.git(path, "update-index", flag.replace("--", "--no-"), str(hook))
        self.run_guard(clone, "worktree", path, "clean", self.head, "main", error="full approved startup")
        self.run_guard(clone, "worktree", path, "clean", self.head, self.baseline)

    def test_close_rejects_wrong_worktree_branch_head_or_moved_base(self):
        clone = self.prepare_clone(fixture=True)
        branch = workflow.FIXTURE_BRANCH
        path = clone / ".claude/worktrees" / branch
        (path / "README.md").write_text("Reviewed candidate\n")
        tip = self.commit(path, "Reviewed candidate")
        args = (path, branch, "origin/workflow-fixture-base", self.head, tip)
        self.run_guard(path, "close", *args)
        self.run_guard(clone, "close", *args, error="literal candidate worktree")
        self.run_guard(path, "close", path, "main", *args[2:], error="Expected branch")
        self.run_guard(path, "close", *args[:-1], self.head, error="Expected HEAD")
        self.run_guard(path, "close", path, branch, "main", self.head, tip, error="origin/<branch>")
        self.git(clone, "update-ref", workflow.FIXTURE_BASE, self.baseline)
        self.assertEqual(self.git(path, "rev-parse", "HEAD"), tip)
        self.run_guard(path, "close", *args, error="merge base changed")

    def test_s3_separates_creation_checkout_and_test_identity(self):
        clone = self.prepare_clone()
        self.assertFalse((clone / "README.md").exists())
        self.assertEqual(self.git(clone, "rev-parse", workflow.POLICY_REF), self.policy)
        self.run_guard(self.source, "checkout-test", self.source, self.head, self.policy, error="disposable workflow")
        self.run_guard(self.source, "checkout-test", clone, self.head, self.head, error="trusted policy")
        self.run_guard(self.source, "checkout-test", clone, "main", self.policy, error="full test candidate")
        self.assertFalse((clone / "README.md").exists())
        self.run_guard(self.source, "checkout-test", clone, self.head, self.policy)
        self.assertEqual((clone / "README.md").read_text(), "Candidate\n")
        self.run_guard(clone, "s3", clone, self.head, self.policy, self.baseline)
        self.run_guard(self.source, "s3", clone, self.head, self.policy, self.baseline,
                       error="literal clone directory")
        self.git(clone, "switch", "--detach", self.baseline)
        self.run_guard(clone, "s3", clone, self.head, self.policy, self.baseline, error="Expected HEAD")


if __name__ == "__main__":
    unittest.main(verbosity=2)
