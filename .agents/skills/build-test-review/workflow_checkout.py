# Copyright 2026, Datadog, Inc.
"""Check Pi stage checkouts and prepare disposable local clones."""

import argparse
import io
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile

POLICY_REF = "refs/remotes/origin/main"
FIXTURE_BRANCH = "workflow-fixture"
FIXTURE_BASE = "refs/remotes/origin/workflow-fixture-base"
FIXTURE_PREFIX = "workflow-fixture-"
TEST_PREFIX = "workflow-test-"
STARTUP_PATHS = (".pi", ".agents", ".claude", ".githooks", ".mcp.json", "AGENTS.md", "CLAUDE.md",
                 "ddprof-lib/src/main/cpp/AGENTS.md")
SKILLS_LINK = Path(".claude/skills")
SKILLS_TARGET = Path(".agents/skills")


def full_sha(value):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{40}", value) is not None


def git_bytes(cwd, *args, data=None):
    overrides = sorted(key for key in os.environ if key.startswith("GIT_"))
    if overrides:
        raise ValueError(f"Unset Git environment overrides: {', '.join(overrides)}")
    result = subprocess.run(
        ["git", "--no-optional-locks", "--no-replace-objects", "-c", "core.fsmonitor=false",
         "-c", "core.warnAmbiguousRefs=true", *args],
        cwd=cwd, env=dict(os.environ, GIT_ALLOW_PROTOCOL="file"), input=data, capture_output=True,
    )
    if result.returncode:
        raise ValueError(f"git {' '.join(args)} failed in {cwd}: {os.fsdecode(result.stderr).strip()}")
    return result.stdout


def git(cwd, *args):
    return os.fsdecode(git_bytes(cwd, *args)).rstrip("\n")


def check_root(path):
    if not path.is_absolute() or path.resolve(strict=True) != path:
        raise ValueError(f"Expected a literal canonical checkout path: {path}")
    if git(path, "rev-parse", "--show-toplevel") != str(path):
        raise ValueError(f"Not the root of the expected checkout: {path}")


def check_object_view(path):
    # The trusted marker writer uses ordinary Git. Reject alternate histories before either view is used.
    if git(path, "for-each-ref", "--format=%(refname)", "refs/replace/"):
        raise ValueError(f"Replacement refs are not supported: {path}")
    grafts = git(path, "rev-parse", "--path-format=absolute", "--git-path", "info/grafts")
    if os.path.lexists(grafts) or git(path, "rev-parse", "--is-shallow-repository") != "false":
        raise ValueError(f"Grafts and shallow history are not supported: {path}")


def check_clean(path):
    index = git(path, "ls-files", "-v", "-z").split("\0")
    if any(entry and entry[0] != "H" for entry in index):
        raise ValueError(f"Unexpected index flags in {path}")
    status = git(path, "status", "--porcelain=v1", "--untracked-files=all", "--ignore-submodules=none")
    if status:
        raise ValueError(f"Checkout index or worktree is not clean: {path}\n{status}")


def check_identity(path, head, branch=None):
    check_root(path)
    check_object_view(path)
    if branch is not None and git(path, "symbolic-ref", "HEAD") != f"refs/heads/{branch}":
        raise ValueError(f"Expected branch {branch} in {path}")
    if (not full_sha(head) or git(path, "rev-parse", "--verify", "HEAD") != head
            or git(path, "cat-file", "-t", head) != "commit"):
        raise ValueError(f"Expected HEAD {head} in {path}")


def tree_entries(path, head, scopes=()):
    entries = {}
    roots = tuple(map(Path, scopes))
    for entry in git_bytes(path, "ls-tree", "-r", "-t", "-z", "--full-tree", head, "--", *scopes).split(b"\0"):
        if entry:
            metadata, name = entry.split(b"\t", 1)
            mode, _, oid = metadata.split()
            relative = Path(os.fsdecode(name))
            # ls-tree -t includes ancestor trees whose IDs also cover out-of-scope files.
            if not roots or any(relative.is_relative_to(root) for root in roots):
                entries[relative] = (mode, oid)
    return entries


def check_checkout_bytes(path, entries, scopes):
    """Match the filesystem to Git tree entries without checkout filters or index stat data."""
    checked = set()
    regular = {}

    def visit(relative):
        file = path / relative
        expected, oid = entries.get(relative, (None, None))
        try:
            mode = file.lstat().st_mode
        except FileNotFoundError:
            if expected is not None:
                raise ValueError(f"Missing checkout entry: {file}") from None
            return
        checked.add(relative)
        if (expected == b"040000" or relative == Path(".")) and stat.S_ISDIR(mode):
            for child in sorted(file.iterdir()):
                if relative != Path(".") or child.name != ".git":
                    visit(relative / child.name)
        elif expected in (b"100644", b"100755") and stat.S_ISREG(mode):
            if bool(mode & stat.S_IXUSR) != (expected == b"100755"):
                raise ValueError(f"Unexpected executable bit: {file}")
            regular[relative] = oid
        elif expected == b"120000" and relative == SKILLS_LINK and stat.S_ISLNK(mode):
            target = "../.agents/skills"
            if (os.readlink(file) != target or file.resolve(strict=True) != path / SKILLS_TARGET
                    or entries.get(SKILLS_TARGET, (None,))[0] != b"040000"
                    or git_bytes(path, "cat-file", "blob", oid.decode("ascii")) != os.fsencode(target)):
                raise ValueError(f"Unexpected skills link target: {file}")
        else:
            raise ValueError(f"Unexpected checkout entry or file type: {file}")

    for relative in scopes:
        for parent in reversed(relative.parents):
            if not (path / parent).is_dir() or (path / parent).is_symlink():
                if not os.path.lexists(path / parent) and relative not in entries:
                    break
                raise ValueError(f"Expected a real checkout directory: {path / parent}")
        else:
            visit(relative)
    if missing := entries.keys() - checked:
        raise ValueError(f"Missing checkout entry: {path / min(missing)}")

    # Batch reads direct blobs; text conversions, smudge filters and stat-cache hits cannot define the evidence.
    blobs = io.BytesIO(git_bytes(path, "cat-file", "--batch", data=b"".join(oid + b"\n" for oid in regular.values())))
    for relative, oid in regular.items():
        header = blobs.readline().split()
        if len(header) != 3 or header[:2] != [oid, b"blob"]:
            raise ValueError(f"Missing checkout blob: {path / relative}")
        if (path / relative).read_bytes() != blobs.read(int(header[2])) or blobs.read(1) != b"\n":
            raise ValueError(f"Checkout bytes do not match the Git blob: {path / relative}")


def check_startup(path, head, approved_startup):
    if not full_sha(approved_startup) or git(path, "cat-file", "-t", approved_startup) != "commit":
        raise ValueError("Expected a full approved startup commit SHA")
    entries = tree_entries(path, approved_startup, STARTUP_PATHS)
    if tree_entries(path, head, STARTUP_PATHS) != entries:
        raise ValueError(f"Unexpected project startup files in {path}: startup tree differs from {approved_startup}")
    check_checkout_bytes(path, entries, map(Path, STARTUP_PATHS))


def check_worktree(path, branch, head, approved_startup):
    check_identity(path, head, branch)
    check_clean(path)
    check_startup(path, head, approved_startup)


def commit_ref(path, ref):
    if git(path, "rev-parse", "--symbolic-full-name", ref) != ref:
        raise ValueError(f"Ambiguous ref: {ref}")
    sha = git(path, "show-ref", "--verify", "--hash", ref)
    if not full_sha(sha) or git(path, "cat-file", "-t", sha) != "commit":
        raise ValueError(f"Expected a direct commit ref: {ref}")
    return sha


def check_close(path, branch, base, merge_base, head, policy):
    if Path.cwd() != path:
        raise ValueError(f"Run the marker from the literal candidate worktree: {path}")
    check_identity(path, head, branch)
    check_policy(path, policy)
    if git(path, "rev-parse", "--symbolic-full-name", "HEAD") != f"refs/heads/{branch}":
        raise ValueError("Ambiguous HEAD")
    if not base.startswith("origin/"):
        raise ValueError("Expected an origin/<branch> marker base")
    base_ref = f"refs/remotes/{base}"
    git(path, "check-ref-format", base_ref)
    actual = git(path, "merge-base", "--all", commit_ref(path, base_ref), head)
    if not full_sha(merge_base) or actual != merge_base:
        raise ValueError(f"Expected one reviewed marker merge base {merge_base}, got {actual}")
    if merge_base == head:
        raise ValueError("The reviewed marker range is empty")
    check_clean(path)


def check_disposable_clone(path, *, fixture):
    prefix = FIXTURE_PREFIX if fixture else TEST_PREFIX
    if path.name != "repo" or not path.parent.name.startswith(prefix):
        raise ValueError(f"Expected the repo under a disposable {prefix} directory: {path}")
    check_root(path)
    git_dir = path / ".git"
    if not git_dir.is_dir() or git_dir.resolve(strict=True) != git_dir:
        raise ValueError(f"Expected a standalone clone with its own .git: {path}")
    for flag in ("--absolute-git-dir", "--git-common-dir"):
        if git(path, "rev-parse", "--path-format=absolute", flag) != str(git_dir):
            raise ValueError(f"Git metadata does not belong to the disposable clone: {path}")
    if os.path.lexists(git_dir / "objects/info/alternates") or os.path.lexists(git_dir / "objects/info/http-alternates"):
        raise ValueError(f"Disposable clones must own their objects: {path}")


def check_policy(path, policy):
    if not full_sha(policy) or commit_ref(path, POLICY_REF) != policy:
        raise ValueError(f"Expected trusted policy {policy} in {path}")


def clone_identity(path, head, policy):
    root, metadata = path.stat(), (path / ".git").stat()
    return f"{root.st_dev}:{root.st_ino}:{metadata.st_dev}:{metadata.st_ino}:{head}:{policy}"


def check_test_clone(path, clone_id, head, policy):
    check_disposable_clone(path, fixture=False)
    if clone_identity(path, head, policy) != clone_id:
        raise ValueError(f"Not the independently issued S3 clone: {path}")


def fixture_worktree(clone):
    destination = clone / ".claude" / "worktrees" / FIXTURE_BRANCH
    for parent in (destination.parent.parent, destination.parent):
        if os.path.lexists(parent) and not stat.S_ISDIR(parent.lstat().st_mode):
            raise ValueError(f"Expected a real directory within the fixture clone: {parent}")
    if os.path.lexists(destination):
        raise ValueError(f"Fixture worktree destination must not exist: {destination}")
    return destination


def prepare_clone(source, head, policy, *, fixture=False):
    """Copy the selected commit and the source's qualified policy ref separately."""
    check_identity(source, head)
    check_clean(source)
    check_policy(source, policy)
    scratch = Path(tempfile.mkdtemp(prefix=FIXTURE_PREFIX if fixture else TEST_PREFIX))
    try:
        clone = scratch.resolve(strict=True) / "repo"
        git(source, "clone", "--no-local", "--no-checkout", "--", str(source), str(clone))
        check_disposable_clone(clone, fixture=fixture)
        git(clone, "cat-file", "-e", f"{head}^{{commit}}")
        git(clone, "fetch", "--no-tags", "--", str(source), policy)
        git(clone, "update-ref", POLICY_REF, policy)
        check_policy(clone, policy)
        if fixture:
            git(clone, "switch", "--detach", head)
            worktree = fixture_worktree(clone)
            git(clone, "update-ref", FIXTURE_BASE, head)
            git(clone, "worktree", "add", "-b", FIXTURE_BRANCH, str(worktree), head)
            print(f"Worktree: {worktree}\nFixture base: {FIXTURE_BASE}")
        else:
            print(f"S3 clone ID: {clone_identity(clone, head, policy)}")
    except (ValueError, OSError):
        shutil.rmtree(scratch)
        raise
    print(f"Clone: {clone}\nTemporary directory: {clone.parent}\nCandidate: {head}\nTrusted policy: {policy}")
    return clone


def checkout_test(path, clone_id, head, policy):
    check_test_clone(path, clone_id, head, policy)
    check_identity(path, head)
    check_policy(path, policy)
    if any(entry.name != ".git" for entry in path.iterdir()):
        raise ValueError(f"Expected the issued clone before its first checkout: {path}")
    git(path, "switch", "--detach", head)


def check_s3(path, clone_id, head, policy, approved_startup):
    if Path.cwd() != path:
        raise ValueError(f"Run the test from the literal clone directory: {path}")
    check_test_clone(path, clone_id, head, policy)
    check_identity(path, head)
    if git(path, "rev-parse", "--symbolic-full-name", "HEAD") != "HEAD":
        raise ValueError(f"Expected a detached test checkout: {path}")
    check_policy(path, policy)
    check_clean(path)
    check_startup(path, head, approved_startup)
    check_checkout_bytes(path, tree_entries(path, head), (Path("."),))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="stage", required=True)
    for stage, fields in {
        "worktree": ("path", "branch", "head", "approved_startup"),
        "close": ("path", "branch", "base", "merge_base", "head", "policy"),
        "fixture": ("head", "policy"),
        "clone-test": ("head", "policy"),
        "checkout-test": ("path", "clone_id", "head", "policy"),
        "s3": ("path", "clone_id", "head", "policy", "approved_startup"),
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
