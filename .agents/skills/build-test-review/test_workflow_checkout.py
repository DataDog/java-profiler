# Copyright 2026, Datadog, Inc.
"""Exercise checkout guards using only newly created local repositories."""

import ast
from contextlib import redirect_stdout
import io
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
import zlib
from unittest.mock import patch

import test_s3_sandbox
import workflow_checkout as workflow


def remove_contents(root):
    """Empty `root` without recursion: Python 3.10's shutil.rmtree recurses once per directory level."""
    stack = [entry.path for entry in os.scandir(root)]
    while stack:
        path = stack[-1]
        if os.path.islink(path) or not os.path.isdir(path):
            os.unlink(path)
            stack.pop()
            continue
        children = [entry.path for entry in os.scandir(path)]
        if children:
            stack.extend(children)
        else:
            os.rmdir(path)
            stack.pop()


class WorkflowCheckoutTests(unittest.TestCase):
    def setUp(self):
        # The guards reject inherited GIT_* variables; some agent harnesses export GIT_EDITOR.
        scrubbed = patch.dict(os.environ, {key: value for key, value in os.environ.items()
                                           if not key.startswith("GIT_")}, clear=True)
        scrubbed.start()
        self.addCleanup(scrubbed.stop)
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name).resolve()
        self.source = self.root / "source"
        self.source.mkdir()
        self.git(self.source, "init", "-q", "-b", "main")
        (self.source / "README.md").write_text("Baseline\n")
        (self.source / ".gitignore").write_text("/.pi/settings.json\n/.claude/worktrees/\n/build/\n")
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
        # Execution argument for s3 runs that must fail on the issued clone first.
        self.no_execution = self.root / "no-execution"

    def git(self, path, *args):
        return subprocess.run(
            ["git", "-c", "user.name=Workflow Fixture", "-c", "user.email=fixture@example.com",
             "-c", "commit.gpgsign=false", *args], cwd=path, capture_output=True, text=True, check=True,
        ).stdout.strip()

    def commit(self, path, message):
        self.git(path, "add", "--all")
        self.git(path, "commit", "-m", message)
        return self.git(path, "rev-parse", "HEAD")

    def run_guard(self, cwd, *args, error=None, env=None):
        run = subprocess.run([sys.executable, "-I", workflow.__file__, *map(str, args)],
                             cwd=cwd, capture_output=True, text=True, env=env)
        if error is None:
            self.assertEqual(run.returncode, 0, run.stderr)
        else:
            self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
            self.assertIn(error, run.stderr)

    def copy_execution(self, clone):
        """Make the S3 execution copy as the documented launch does, with `cp -a` of the issued clone."""
        execution = self.root / f"execution-{clone.parent.name}"
        subprocess.run(["cp", "-a", "--", f"{clone}/.", str(execution)], check=True)
        return execution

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
        self.assertEqual(self.git(clone, "rev-parse", workflow.ORIGIN_MAIN), self.head)
        self.assertEqual(self.git(clone, "remote"), "")
        self.assertEqual(self.git(worktree, "merge-base", workflow.ORIGIN_MAIN, "HEAD"), self.head)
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

    def test_test_clone_has_no_origin_refs(self):
        clone, _ = self.prepare_clone()
        self.assertEqual(self.git(clone, "for-each-ref", "refs/remotes"), "")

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
        self.run_guard(clone, "worktree", *args, error="bytes do not match")
        self.git(path, "add", str(hook))
        self.run_guard(clone, "worktree", *args, error="bytes do not match")
        changed = self.commit(path, "Change startup input")
        self.run_guard(clone, "worktree", path, workflow.FIXTURE_BRANCH, changed, self.baseline,
                       error="Unexpected project startup files")
        self.git(path, "switch", "--detach", self.head)
        self.git(path, "switch", "-c", "clean")
        for name, error in ((".pi/settings.json", "Unexpected checkout entry"),
                            (".mcp.json", "Unexpected checkout entry"), ("notes.txt", "not clean")):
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
        self.run_guard(clone, "s3", clone, clone_id, self.head, self.policy, self.baseline, self.no_execution,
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
        self.run_guard(fixture, "s3", fixture, clone_id, self.head, self.policy, self.baseline, self.no_execution,
                       error="disposable workflow-test-")
        self.run_guard(self.source, "checkout-test", other, clone_id, self.head, self.policy,
                       error="independently issued S3 clone")
        self.assertFalse((other / "README.md").exists())
        self.run_guard(self.source, "checkout-test", other, other_id, self.head, self.policy)
        self.run_guard(other, "s3", other, clone_id, self.head, self.policy, self.baseline, self.no_execution,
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
        self.run_guard(clone, "s3", *args, self.baseline, self.no_execution, error="bytes do not match the Git blob")

    def test_s3_rejects_git_clean_ignored_source(self):
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy)
        self.run_guard(self.source, "checkout-test", *args)
        execution = self.copy_execution(clone)
        self.run_guard(clone, "s3", *args, self.baseline, execution)
        (clone / ".git/info/exclude").write_text("/ignored-source\n")
        overlay = clone / "ignored-source"
        overlay.write_text("Unreviewed source\n")
        self.assertEqual(self.git(clone, "status", "--porcelain"), "")
        self.run_guard(clone, "s3", *args, self.baseline, execution, error="Unexpected checkout entry")
        overlay.unlink()
        self.run_guard(clone, "s3", *args, self.baseline, execution)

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
        execution = self.copy_execution(clone)
        self.run_guard(clone, "s3", *args, self.baseline, execution)
        self.run_guard(self.source, "s3", *args, self.baseline, execution, error="literal clone directory")
        self.git(clone, "switch", "-c", "same-commit")
        self.run_guard(clone, "s3", *args, self.baseline, execution, error="detached test checkout")
        self.git(clone, "switch", "--detach", self.baseline)
        self.run_guard(clone, "s3", *args, self.baseline, execution, error="Expected HEAD")

    def test_guard_rejects_local_config_that_can_run_commands_before_status(self):
        sentinel = self.root / "filter-ran"
        (self.source / ".gitattributes").write_text("README.md filter=probe\n")
        head = self.commit(self.source, "Select a filter")
        (self.source / "README.md").touch()
        for key, value in (("filter.probe.clean", f"touch {sentinel}; cat"), ("core.hooksPath", ".hooks"),
                           ("include.path", "other.config"), ("diff.probe.textconv", "cat"),
                           ("extensions.worktreeConfig", "true")):
            with self.subTest(key=key):
                self.git(self.source, "config", key, value)
                self.run_guard(self.source, "worktree", self.source, "candidate", head, self.baseline,
                               error="Unsupported local Git config")
                self.git(self.source, "config", "--unset", key)
        self.assertFalse(sentinel.exists())
        self.run_guard(self.source, "worktree", self.source, "candidate", head, self.baseline)

    def test_guard_rejects_submodules_before_recursive_status(self):
        sentinel = self.root / "submodule-filter-ran"
        nested = self.source / "vendor"
        nested.mkdir()
        self.git(nested, "init", "-q")
        (nested / ".gitattributes").write_text("data.txt filter=probe\n")
        (nested / "data.txt").write_text("Nested\n")
        self.commit(nested, "Nested repository")
        self.git(nested, "config", "filter.probe.clean", f"touch {sentinel}; cat")
        head = self.commit(self.source, "Add a submodule")
        later = (nested / "data.txt").stat().st_mtime + 10
        os.utime(nested / "data.txt", (later, later))
        self.run_guard(self.source, "worktree", self.source, "candidate", head, self.baseline,
                       error="Submodules are not supported")
        self.assertFalse(sentinel.exists())

    def test_s3_matches_the_execution_copy_and_allows_only_ignored_outputs(self):
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy, self.baseline)
        self.run_guard(self.source, "checkout-test", *args[:4])
        execution = self.copy_execution(clone)
        self.run_guard(clone, "s3", *args, execution)
        output = execution / "build/classes/Example.class"
        output.parent.mkdir(parents=True)
        output.write_text("Build output\n")
        self.run_guard(clone, "s3", *args, execution)
        (execution / ".git/HEAD").write_text(f"{self.baseline}\n")
        self.run_guard(clone, "s3", *args, execution, error="execution copy detached at")
        (execution / ".git/HEAD").write_text(f"{self.head}\n")
        self.git(execution, "switch", "--detach", self.baseline)
        self.run_guard(clone, "s3", *args, execution, error="execution copy detached at")
        self.git(execution, "switch", "--detach", self.head)
        readme = execution / "README.md"
        readme.write_text("Baseline\n")
        self.run_guard(clone, "s3", *args, execution, error="bytes do not match the Git blob")
        readme.write_text("Candidate\n")
        unreviewed = execution / "ddprof-lib/src/main/cpp/unreviewed.cpp"
        unreviewed.write_text("// unreviewed source\n")
        self.run_guard(clone, "s3", *args, execution, error="Unexpected untracked entry")
        home = self.root / "home"
        (home / ".config/git").mkdir(parents=True)
        (home / ".config/git/ignore").write_text("unreviewed.cpp\n")
        env = {key: value for key, value in os.environ.items() if key != "XDG_CONFIG_HOME"}
        self.run_guard(clone, "s3", *args, execution, error="Unexpected untracked entry", env=dict(env, HOME=str(home)))
        hide = unreviewed.parent / ".gitignore"
        hide.write_text("*\n")
        self.run_guard(clone, "s3", *args, execution, error="untracked ignore file")
        hide.unlink()
        unreviewed.unlink()
        self.run_guard(clone, "s3", *args, execution)
        root_link = self.root / "root-link"
        root_link.symlink_to(self.root)
        self.run_guard(clone, "s3", *args, root_link / execution.name, error="literal canonical execution copy")
        # Copies that only the disjointness check rejects: the clone's walk skips .git, and /repo/ is ignored.
        subprocess.run(["cp", "-a", "--", f"{execution}/.", str(clone / ".git/execution")], check=True)
        (clone / ".git/info/exclude").write_text("/repo/\n")
        subprocess.run(["cp", "-a", "--", f"{execution}/.", str(clone.parent)], check=True)
        for other in (clone, clone / ".git/execution", clone.parent):
            self.run_guard(clone, "s3", *args, other, error="disjoint from the issued clone")

    def test_execution_check_reports_a_failed_ignore_query(self):
        clone, clone_id = self.prepare_clone()
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.head, self.policy)
        execution = self.copy_execution(clone)
        failed = subprocess.CompletedProcess([], 128, b"", b"fatal: probe")
        with patch.object(workflow.subprocess, "run", return_value=failed):
            with self.assertRaisesRegex(ValueError, "check-ignore failed .*fatal: probe"):
                workflow.check_execution(execution, clone, self.head)

    def test_checkout_ignores_global_config_and_repository_hooks(self):
        sentinel = self.root / "command-ran"
        home = self.root / "home"
        home.mkdir()
        attributes = home / "attributes"
        attributes.write_text("* filter=probe\n")
        (home / ".gitconfig").write_text(f"[core]\n\tattributesFile = {attributes}\n"
                                         f"[filter \"probe\"]\n\tsmudge = touch {sentinel}; cat\n")
        clone, clone_id = self.prepare_clone()
        hook = clone / ".git/hooks/post-checkout"
        hook.write_text(f"#!/bin/sh\ntouch {sentinel}\n")
        hook.chmod(0o755)
        env = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.head, self.policy, env=dict(env, HOME=str(home)))
        self.assertFalse(sentinel.exists())
        self.assertEqual((clone / "README.md").read_text(), "Candidate\n")

    def test_guard_rejects_object_whose_bytes_do_not_hash_to_its_id(self):
        extension = self.source / ".pi/extensions/example.ts"
        oid = self.git(self.source, "rev-parse", f"{self.head}:.pi/extensions/example.ts")
        loose = self.source / ".git/objects" / oid[:2] / oid[2:]
        forged = b"// forged startup input\n"
        loose.chmod(0o644)
        loose.write_bytes(zlib.compress(b"blob %d\0%s" % (len(forged), forged)))
        extension.write_bytes(forged)
        self.run_guard(self.source, "worktree", self.source, "candidate", self.head, self.baseline,
                       error="does not match its ID")

    def test_s3_rejects_redirected_object_directory(self):
        clone, clone_id = self.prepare_clone()
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.head, self.policy)
        objects = clone / ".git/objects"
        moved = self.root / "shared-objects"
        objects.rename(moved)
        objects.symlink_to(moved)
        self.run_guard(clone, "s3", clone, clone_id, self.head, self.policy, self.baseline, self.no_execution,
                       error="must own their objects")
        objects = self.source / ".git/objects"
        objects.rename(self.root / "source-objects")
        objects.symlink_to(self.root / "source-objects")
        self.run_guard(self.source, "worktree", self.source, "candidate", self.head, self.baseline,
                       error="objects must be a real directory")

    def test_startup_covers_instruction_files_at_any_depth(self):
        nested = self.source / "ddprof-test/AGENTS.md"
        nested.parent.mkdir()
        nested.write_text("Unreviewed instructions\n")
        head = self.commit(self.source, "Add nested instructions")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, self.baseline,
                       error="Unexpected project startup files")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, head)
        (self.source / ".git/info/exclude").write_text("/build/\n")
        overlay = self.source / "build/CLAUDE.md"
        overlay.parent.mkdir()
        overlay.write_text("Ignored instructions\n")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, head,
                       error="untracked instruction file")
        overlay.unlink()
        native = self.source / "ddprof-lib/src"
        native.rename(self.root / "native-copy")
        native.symlink_to(self.root / "native-copy")
        self.run_guard(self.source, "worktree", self.source, "candidate", head, head,
                       error="Expected a real checkout directory")

    def test_clone_test_carries_an_approved_startup_commit_from_an_uncopied_ref(self):
        self.git(self.source, "switch", "-c", "approved", self.head)
        (self.source / "approved.txt").write_text("Source-only approval\n")
        approved = self.commit(self.source, "Approved startup")
        self.git(self.source, "update-ref", "refs/approved/startup", approved)
        self.git(self.source, "switch", "candidate")
        self.git(self.source, "branch", "-D", "approved")
        with patch.object(tempfile, "tempdir", str(self.root)), redirect_stdout(io.StringIO()) as output:
            clone = workflow.prepare_clone(self.source, self.head, self.policy, approved)
        clone_id = output.getvalue().split("S3 clone ID: ")[1].splitlines()[0]
        self.assertEqual(self.git(clone, "remote"), "")
        self.run_guard(self.source, "checkout-test", clone, clone_id, self.head, self.policy)
        self.run_guard(clone, "s3", clone, clone_id, self.head, self.policy, approved, self.copy_execution(clone))

    def test_s3_walks_deep_trees_and_accepts_only_matching_source_links(self):
        self.addCleanup(remove_contents, self.root)
        deep = self.source
        for _ in range(1100):  # Path.mkdir(parents=True) and os.makedirs recurse once per level.
            deep /= "d"
            deep.mkdir()
        (deep / "leaf.txt").write_text("Deep\n")
        link = self.source / "fixtures/readme"
        link.parent.mkdir()
        link.symlink_to("../README.md")
        self.head = self.commit(self.source, "Deep tree and source link")
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy)
        self.run_guard(self.source, "checkout-test", *args)
        execution = self.copy_execution(clone)
        self.run_guard(clone, "s3", *args, self.baseline, execution)
        (clone / "fixtures/readme").unlink()
        (clone / "fixtures/readme").symlink_to("../policy.txt")
        self.run_guard(clone, "s3", *args, self.baseline, execution, error="Unexpected link target")

    def test_policy_follows_the_hooks_policy_ref(self):
        self.git(self.source, "update-ref", "-d", workflow.POLICY_REF)
        self.run_guard(self.source, "marker-source", self.source, self.policy, error="No verifiable policy ref")
        self.git(self.source, "update-ref", workflow.ORIGIN_MAIN, self.policy)
        self.git(self.source, "remote", "add", "origin", "https://example.com/fork/java-profiler.git")
        self.run_guard(self.source, "marker-source", self.source, self.policy, error="No verifiable policy ref")
        self.git(self.source, "remote", "set-url", "origin", "git@github.com:DataDog/java-profiler.git")
        self.run_guard(self.source, "marker-source", self.source, self.policy, error="No regular utils/review-marker.py")
        self.git(self.source, "update-ref", workflow.POLICY_REF, self.head)
        self.run_guard(self.source, "marker-source", self.source, self.policy, error="Expected trusted policy")

    def test_marker_source_emits_the_policy_blob_bytes(self):
        self.git(self.source, "switch", "--detach", self.policy)
        script = self.source / "utils/review-marker.py"
        script.parent.mkdir()
        script.write_bytes(b"print('trusted writer')\r\n")
        policy = self.commit(self.source, "Policy with a marker writer")
        self.git(self.source, "update-ref", workflow.POLICY_REF, policy)
        self.git(self.source, "switch", "candidate")
        run = subprocess.run([sys.executable, "-I", workflow.__file__, "marker-source", str(self.source), policy],
                             cwd=self.source, capture_output=True)
        self.assertEqual(run.returncode, 0, run.stderr)
        self.assertEqual(run.stdout, b"print('trusted writer')\r\n")

    @unittest.skipUnless(test_s3_sandbox.REQUIRED or test_s3_sandbox.bubblewrap_works(),
                         "needs unprivileged Bubblewrap")
    def test_s3_guard_runs_inside_the_command_sandbox(self):
        clone, clone_id = self.prepare_clone()
        args = (clone, clone_id, self.head, self.policy)
        self.run_guard(self.source, "checkout-test", *args)
        helper = Path(workflow.__file__).resolve().parent
        execution, scratch = self.copy_execution(clone), self.root / "scratch"
        scratch.mkdir()
        command = " ".join(["python3", "-I", str(helper / "workflow_checkout.py"), "s3", *map(str, args),
                            self.baseline, str(execution)])
        env = dict(PATH="/usr/bin:/bin", S3_CLONE=str(clone), S3_EXECUTION=str(execution),
                   S3_SCRATCH=str(scratch), S3_HELPER=str(helper))
        build = f"mkdir {execution}/build && touch {execution}/build/output && {command}"
        run = subprocess.run([str(test_s3_sandbox.SANDBOX), build], env=env, capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertTrue((execution / "build/output").exists())
        run = subprocess.run([str(test_s3_sandbox.SANDBOX), command.replace(self.head, self.baseline, 1)],
                             env=env, capture_output=True, text=True)
        self.assertEqual(run.returncode, 1)
        self.assertIn("independently issued S3 clone", run.stderr)
        run = subprocess.run([str(test_s3_sandbox.SANDBOX), f"touch {execution}/unreviewed && {command}"],
                             env=env, capture_output=True, text=True)
        self.assertEqual(run.returncode, 1)
        self.assertIn("Unexpected untracked entry", run.stderr)


class CanonicalUrlTests(unittest.TestCase):
    HOOKS = (".claude/hooks/require-gradle-wrapper.py", ".claude/hooks/require-fresh-review.py",
             ".claude/hooks/protect-knowledgebase.py", ".githooks/pre-push")

    def test_canonical_url_matches_the_hooks(self):
        root = Path(workflow.__file__).resolve().parents[3]
        for hook in self.HOOKS:
            with self.subTest(hook=hook):
                tree = ast.parse((root / hook).read_text(encoding="utf-8"))
                assign = [node for node in tree.body if isinstance(node, ast.Assign)
                          and [getattr(target, "id", None) for target in node.targets] == ["CANONICAL_URL"]]
                self.assertEqual(len(assign), 1)
                namespace = {"re": re}
                exec(compile(ast.Module(assign, []), hook, "exec"), namespace)
                pattern = namespace["CANONICAL_URL"]
                self.assertEqual((pattern.pattern, pattern.flags),
                                 (workflow.CANONICAL_URL.pattern, workflow.CANONICAL_URL.flags))


if __name__ == "__main__":
    unittest.main(verbosity=2)
