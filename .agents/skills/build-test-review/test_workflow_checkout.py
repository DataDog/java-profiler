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
        skills = self.source / ".agents/skills"
        skills.mkdir(parents=True)
        (skills / "example.md").write_text("Fixture skill\n")
        (self.source / ".claude").mkdir()
        (self.source / ".claude/skills").symlink_to("../.agents/skills")
        native = self.source / "ddprof-lib/src/main/cpp"
        native.mkdir(parents=True)
        (native / "AGENTS.md").write_text("Native instructions\n")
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
        with patch.object(tempfile, "tempdir", str(self.root)), redirect_stdout(io.StringIO()) as output:
            clone = workflow.prepare_clone(self.source, self.head, self.policy, fixture=fixture)
        if fixture:
            return clone
        issuance = [line.removeprefix("S3 clone ID: ") for line in output.getvalue().splitlines()
                    if line.startswith("S3 clone ID: ")]
        self.assertEqual(len(issuance), 1, output.getvalue())
        return clone, issuance[0]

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

    def test_fixture_rejects_symlinked_worktree_destination_before_add(self):
        outside = self.root / "outside-clone"
        outside.mkdir()
        (self.source / ".claude/skills").unlink()
        (self.source / ".claude").rmdir()
        (self.source / ".claude").symlink_to(outside)
        self.head = self.commit(self.source, "Fixture with redirected parent")
        with patch.object(workflow, "git", wraps=workflow.git) as git:
            with self.assertRaisesRegex(ValueError, "real directory within the fixture clone"):
                self.prepare_clone(fixture=True)
        self.assertFalse(any("worktree" in call.args[1:] for call in git.call_args_list))
        self.assertEqual(list(outside.iterdir()), [])
        self.assertEqual(list(self.root.glob("workflow-fixture-*")), [])

    def test_fixture_rejects_symlinked_worktrees_or_existing_leaf(self):
        clone = self.prepare_clone(fixture=True)
        path = clone / ".claude/worktrees" / workflow.FIXTURE_BRANCH
        with self.assertRaisesRegex(ValueError, "destination must not exist"):
            workflow.fixture_worktree(clone)
        self.git(clone, "worktree", "remove", str(path))
        path.parent.rmdir()
        path.parent.symlink_to(self.root / "nonexistent")
        with self.assertRaisesRegex(ValueError, "real directory within the fixture clone"):
            workflow.fixture_worktree(clone)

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
        for name, error in ((".pi/settings.json", "Unexpected checkout entry"),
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

    def test_startup_allows_native_source_change_but_not_native_instructions(self):
        native = self.source / "ddprof-lib/src/main/cpp"
        (native / "example.cpp").write_text("// new source\n")
        head = self.commit(self.source, "Change source beside native instructions")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, self.baseline)
        (native / "AGENTS.md").write_text("Other instructions\n")
        head = self.commit(self.source, "Change native instructions")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, self.baseline,
                       error="Unexpected project startup files")

    def test_startup_rejects_git_clean_non_blob_extension_bytes(self):
        (self.source / ".gitattributes").write_text("*.ts text eol=crlf\n")
        self.head = self.commit(self.source, "Select CRLF checkout bytes")
        clone = self.prepare_clone(fixture=True)
        path = clone / ".claude/worktrees" / workflow.FIXTURE_BRANCH
        self.assertIn(b"\r\n", (path / ".pi/extensions/example.ts").read_bytes())
        self.assertEqual(self.git(path, "status", "--porcelain"), "")
        self.run_guard(path, "worktree", path, workflow.FIXTURE_BRANCH, self.head, self.baseline,
                       error="bytes do not match the Git blob")

    def test_startup_rejects_git_clean_link_materialized_as_regular_file(self):
        clone, clone_id = self.prepare_clone()
        self.git(clone, "config", "core.symlinks", "false")
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.head, self.policy)
        link = clone / ".claude/skills"
        self.assertFalse(link.is_symlink())
        self.assertEqual(link.read_text(), "../.agents/skills")
        self.assertEqual(self.git(clone, "status", "--porcelain"), "")
        self.run_guard(clone, "s3", clone, clone_id, self.head, self.policy, self.baseline,
                       error="Unexpected checkout entry or file type")

    def test_startup_rejects_committed_link_to_unverified_content(self):
        link = self.source / ".claude/skills"
        link.unlink()
        link.symlink_to("../README.md")
        head = self.commit(self.source, "Redirect skills link")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, head,
                       error="Unexpected skills link target")

    def test_close_rejects_wrong_worktree_branch_head_or_moved_base(self):
        clone = self.prepare_clone(fixture=True)
        branch = workflow.FIXTURE_BRANCH
        path = clone / ".claude/worktrees" / branch
        (path / "README.md").write_text("Reviewed candidate\n")
        tip = self.commit(path, "Reviewed candidate")
        args = (path, branch, "origin/workflow-fixture-base", self.head, tip, self.policy)
        self.run_guard(path, "close", *args)
        self.run_guard(clone, "close", *args, error="literal candidate worktree")
        self.run_guard(path, "close", path, "main", *args[2:], error="Expected branch")
        self.run_guard(path, "close", *args[:-2], self.head, self.policy, error="Expected HEAD")
        self.run_guard(path, "close", *args[:-1], self.head, error="trusted policy")
        self.run_guard(path, "close", path, branch, "main", self.head, tip, self.policy, error="origin/<branch>")
        self.git(clone, "update-ref", workflow.FIXTURE_BASE, self.baseline)
        self.assertEqual(self.git(path, "rev-parse", "HEAD"), tip)
        self.run_guard(path, "close", *args, error="one reviewed marker merge base")

    def test_close_rejects_replacement_refs_grafts_and_ambiguous_marker_ref(self):
        clone = self.prepare_clone(fixture=True)
        path = clone / ".claude/worktrees" / workflow.FIXTURE_BRANCH
        (path / "README.md").write_text("Reviewed candidate\n")
        tip = self.commit(path, "Reviewed candidate")
        args = (path, workflow.FIXTURE_BRANCH, "origin/workflow-fixture-base", self.head, tip, self.policy)
        self.run_guard(path, "close", *args)
        self.git(path, "replace", tip, self.policy)
        self.assertEqual(self.git(path, "rev-parse", "HEAD"), tip)
        self.assertNotEqual(self.git(path, "merge-base", workflow.FIXTURE_BASE, "HEAD"), self.head)
        self.run_guard(path, "close", *args, error="Replacement refs")
        self.git(path, "replace", "-d", tip)
        grafts = clone / ".git/info/grafts"
        grafts.write_text(f"{tip} {self.baseline}\n")
        self.run_guard(path, "close", *args, error="Grafts and shallow history")
        grafts.unlink()
        shadow = f"refs/tags/{workflow.FIXTURE_BASE}"
        self.git(path, "update-ref", shadow, self.baseline)
        self.run_guard(path, "close", *args, error="Ambiguous ref")
        self.git(path, "update-ref", "-d", shadow)
        self.run_guard(path, "close", *args)

    def test_close_rejects_empty_range(self):
        clone = self.prepare_clone(fixture=True)
        path = clone / ".claude/worktrees" / workflow.FIXTURE_BRANCH
        self.run_guard(path, "close", path, workflow.FIXTURE_BRANCH, "origin/workflow-fixture-base",
                       self.head, self.head, self.policy, error="range is empty")

    def test_s3_rejects_fixture_parent_and_another_clone_of_same_commit(self):
        clone, clone_id = self.prepare_clone()
        other, other_id = self.prepare_clone()
        fixture = self.prepare_clone(fixture=True)
        fixture_worktree = fixture / ".claude/worktrees" / workflow.FIXTURE_BRANCH
        self.git(fixture, "worktree", "remove", str(fixture_worktree))
        self.assertEqual(self.git(fixture, "rev-parse", "HEAD"), self.head)
        self.run_guard(self.source, "checkout-test", fixture, clone_id, self.head, self.policy,
                       error="disposable workflow-test-")
        self.run_guard(fixture, "s3", fixture, clone_id, self.head, self.policy, self.baseline,
                       error="disposable workflow-test-")
        self.run_guard(self.source, "checkout-test", other, clone_id, self.head, self.policy,
                       error="independently issued S3 clone")
        self.assertFalse((other / "README.md").exists())
        self.run_guard(self.source, "checkout-test", other, other_id, self.head, self.policy)
        self.run_guard(other, "s3", other, clone_id, self.head, self.policy, self.baseline,
                       error="independently issued S3 clone")
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.baseline, self.policy,
                       error="independently issued S3 clone")
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.head, self.head,
                       error="independently issued S3 clone")

    def test_s3_rejects_git_clean_non_blob_source(self):
        (self.source / ".gitattributes").write_text("README.md text eol=crlf\n")
        self.head = self.commit(self.source, "Select CRLF source checkout")
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy)
        self.run_guard(self.source, "checkout-test", *args)
        readme = clone / "README.md"
        self.assertEqual(readme.read_bytes(), b"Candidate\r\n")
        self.assertEqual(self.git(clone, "status", "--porcelain"), "")
        self.run_guard(clone, "s3", *args, self.baseline, error="bytes do not match the Git blob")

    def test_s3_rejects_git_clean_ignored_source(self):
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy)
        self.run_guard(self.source, "checkout-test", *args)
        self.run_guard(clone, "s3", *args, self.baseline)
        (clone / ".git/info/exclude").write_text("/ignored-source\n")
        overlay = clone / "ignored-source"
        overlay.write_text("Unreviewed source\n")
        self.assertEqual(self.git(clone, "status", "--porcelain"), "")
        self.run_guard(clone, "s3", *args, self.baseline, error="Unexpected checkout entry")
        overlay.unlink()
        self.run_guard(clone, "s3", *args, self.baseline)

    def test_s3_separates_creation_checkout_and_test_identity(self):
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy)
        self.assertFalse((clone / "README.md").exists())
        self.assertEqual(self.git(clone, "rev-parse", workflow.POLICY_REF), self.policy)
        self.run_guard(self.source, "checkout-test", self.source, *args[1:], error="disposable workflow-test-")
        self.git(clone, "update-ref", "HEAD", self.baseline)
        self.run_guard(self.source, "checkout-test", *args, error="Expected HEAD")
        self.git(clone, "update-ref", "HEAD", self.head)
        readme = clone / "README.md"
        readme.write_text("Existing file\n")
        self.run_guard(self.source, "checkout-test", *args, error="before its first checkout")
        self.assertEqual(readme.read_text(), "Existing file\n")
        readme.unlink()
        self.run_guard(self.source, "checkout-test", *args)
        self.assertEqual(readme.read_text(), "Candidate\n")
        self.run_guard(clone, "s3", *args, self.baseline)
        self.run_guard(self.source, "s3", *args, self.baseline, error="literal clone directory")
        self.git(clone, "switch", "-c", "same-commit")
        self.run_guard(clone, "s3", *args, self.baseline, error="detached test checkout")
        self.git(clone, "switch", "--detach", self.baseline)
        self.run_guard(clone, "s3", *args, self.baseline, error="Expected HEAD")


if __name__ == "__main__":
    unittest.main(verbosity=2)
