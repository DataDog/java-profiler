# Copyright 2026, Datadog, Inc.
"""Check Pi stage checkouts and prepare disposable local clones."""

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

POLICY_REF = "refs/remotes/origin/main"
FIXTURE_BRANCH = "workflow-fixture"
FIXTURE_BASE = "refs/remotes/origin/workflow-fixture-base"
STARTUP_PATHS = (".pi", ".agents", ".claude", ".githooks", ".mcp.json", "AGENTS.md", "CLAUDE.md")


def full_sha(value):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{40}", value) is not None


def git(cwd, *args):
    overrides = sorted(key for key in os.environ if key.startswith("GIT_"))
    if overrides:
        raise ValueError(f"Unset Git environment overrides: {', '.join(overrides)}")
    result = subprocess.run(
        ["git", "--no-optional-locks", "--no-replace-objects", "-c", "core.fsmonitor=false", *args],
        cwd=cwd, env=dict(os.environ, GIT_ALLOW_PROTOCOL="file"), capture_output=True, text=True,
    )
    if result.returncode:
        raise ValueError(f"git {' '.join(args)} failed in {cwd}: {result.stderr.strip()}")
    return result.stdout.rstrip("\n")


def check_root(path):
    if not path.is_absolute() or path.resolve(strict=True) != path:
        raise ValueError(f"Expected a literal canonical checkout path: {path}")
    if git(path, "rev-parse", "--show-toplevel") != str(path):
        raise ValueError(f"Not the root of the expected checkout: {path}")


def check_clean(path):
    index = git(path, "ls-files", "-v", "-z").split("\0")
    if any(entry and entry[0] != "H" for entry in index):
        raise ValueError(f"Unexpected index flags in {path}")
    status = git(path, "status", "--porcelain=v1", "--untracked-files=all", "--ignore-submodules=none")
    if status:
        raise ValueError(f"Checkout index or worktree is not clean: {path}\n{status}")


def check_identity(path, head, branch=None):
    check_root(path)
    if branch is not None and git(path, "symbolic-ref", "HEAD") != f"refs/heads/{branch}":
        raise ValueError(f"Expected branch {branch} in {path}")
    if not full_sha(head) or git(path, "rev-parse", "HEAD") != head:
        raise ValueError(f"Expected HEAD {head} in {path}")


def check_startup(path, head, approved_startup):
    check_clean(path)
    if not full_sha(approved_startup):
        raise ValueError("Expected a full approved startup commit SHA")
    changed = git(path, "diff", "--name-only", "--no-ext-diff", "--no-textconv",
                  approved_startup, head, "--", *STARTUP_PATHS)
    # Omitting the standard excludes is intentional: Pi can load ignored project files.
    overlays = git(path, "ls-files", "--others", "--", *STARTUP_PATHS)
    if changed or overlays:
        raise ValueError(f"Unexpected project startup files in {path}:\n{changed}\n{overlays}")


def check_worktree(path, branch, head, approved_startup):
    check_identity(path, head, branch)
    check_startup(path, head, approved_startup)


def check_close(path, branch, base, merge_base, head):
    if Path.cwd() != path:
        raise ValueError(f"Run the marker from the literal candidate worktree: {path}")
    check_identity(path, head, branch)
    if not base.startswith("origin/"):
        raise ValueError("Expected an origin/<branch> marker base")
    base_ref = f"refs/remotes/{base}"
    git(path, "check-ref-format", base_ref)
    actual = git(path, "merge-base", "--all", base_ref, head)
    if not full_sha(merge_base) or actual != merge_base:
        raise ValueError(f"Marker merge base changed: reviewed {merge_base}, current {actual}")


def check_disposable_clone(path):
    if path.name != "repo" or not path.parent.name.startswith(("workflow-fixture-", "workflow-test-")):
        raise ValueError(f"Expected the repo under a disposable workflow directory: {path}")
    check_root(path)
    git_dir = path / ".git"
    if not git_dir.is_dir() or git_dir.resolve(strict=True) != git_dir:
        raise ValueError(f"Expected a standalone clone with its own .git: {path}")
    for flag in ("--absolute-git-dir", "--git-common-dir"):
        if git(path, "rev-parse", "--path-format=absolute", flag) != str(git_dir):
            raise ValueError(f"Git metadata does not belong to the disposable clone: {path}")


def check_policy(path, policy):
    if not full_sha(policy) or git(path, "rev-parse", "--verify", POLICY_REF) != policy:
        raise ValueError(f"Expected trusted policy {policy} in {path}")


def prepare_clone(source, head, policy, *, fixture=False):
    """Copy the selected commit and the source's qualified policy ref separately."""
    check_identity(source, head)
    check_clean(source)
    check_policy(source, policy)
    scratch = Path(tempfile.mkdtemp(prefix="workflow-fixture-" if fixture else "workflow-test-"))
    try:
        clone = scratch.resolve(strict=True) / "repo"
        git(source, "clone", "--no-local", "--no-checkout", "--", str(source), str(clone))
        check_disposable_clone(clone)
        git(clone, "cat-file", "-e", f"{head}^{{commit}}")
        git(clone, "fetch", "--no-tags", "--", str(source), policy)
        git(clone, "update-ref", POLICY_REF, policy)
        check_policy(clone, policy)
        if fixture:
            git(clone, "switch", "--detach", head)
            git(clone, "update-ref", FIXTURE_BASE, head)
            worktree = clone / ".claude" / "worktrees" / FIXTURE_BRANCH
            git(clone, "worktree", "add", "-b", FIXTURE_BRANCH, str(worktree), head)
            print(f"Worktree: {worktree}\nFixture base: {FIXTURE_BASE}")
    except (ValueError, OSError):
        shutil.rmtree(scratch)
        raise
    print(f"Clone: {clone}\nTemporary directory: {clone.parent}\nCandidate: {head}\nTrusted policy: {policy}")
    return clone


def checkout_test(path, head, policy):
    check_disposable_clone(path)
    check_policy(path, policy)
    if not full_sha(head):
        raise ValueError("Expected a full test candidate SHA")
    git(path, "switch", "--detach", head)


def check_s3(path, head, policy, approved_startup):
    if Path.cwd() != path:
        raise ValueError(f"Run the test from the literal clone directory: {path}")
    check_disposable_clone(path)
    check_identity(path, head)
    check_policy(path, policy)
    check_startup(path, head, approved_startup)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="stage", required=True)
    for stage, fields in {
        "worktree": ("path", "branch", "head", "approved_startup"),
        "close": ("path", "branch", "base", "merge_base", "head"),
        "fixture": ("head", "policy"),
        "clone-test": ("head", "policy"),
        "checkout-test": ("path", "head", "policy"),
        "s3": ("path", "head", "policy", "approved_startup"),
    }.items():
        command = commands.add_parser(stage)
        for field in fields:
            command.add_argument(field, type=Path if field == "path" else str)
    args = vars(parser.parse_args())
    stage = args.pop("stage")
    try:
        if stage in {"fixture", "clone-test"}:
            prepare_clone(Path.cwd(), **args, fixture=stage == "fixture")
        else:
            {"worktree": check_worktree, "close": check_close, "checkout-test": checkout_test,
             "s3": check_s3}[stage](**args)
    except (ValueError, OSError) as error:
        parser.exit(1, f"{stage}: {error}\n")


if __name__ == "__main__":
    main()
