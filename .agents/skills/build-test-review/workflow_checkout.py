# Copyright 2026, Datadog, Inc.
"""Check Pi stage checkouts and prepare disposable local clones."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile

POLICY_REF = "refs/ddprof-policy/main"
ORIGIN_MAIN = "refs/remotes/origin/main"
# Same pattern as CANONICAL_URL in the hooks' policy loaders; a test checks that the copies match.
CANONICAL_URL = re.compile(r"(?:https://github\.com/|ssh://git@github\.com/|git@github\.com:)"
                           r"datadog/java-profiler(?:\.git)?/?", re.I | re.A)
FIXTURE_BRANCH = "workflow-fixture"
FIXTURE_BASE = "refs/remotes/origin/workflow-fixture-base"
FIXTURE_PREFIX = "workflow-fixture-"
TEST_PREFIX = "workflow-test-"
STARTUP_PATHS = (".pi", ".agents", ".claude", ".githooks", ".mcp.json", "AGENTS.md", "CLAUDE.md")
INSTRUCTION_NAMES = ("AGENTS.md", "CLAUDE.md")
MARKER_SCRIPT = Path("utils/review-marker.py")
SKILLS_LINK = Path(".claude/skills")
SKILLS_TARGET = Path(".agents/skills")
# Repository-local keys that cannot name a command, hook, filter, include or object source.
ALLOWED_CONFIG = re.compile(r"core\.(?:repositoryformatversion|filemode|bare|logallrefupdates|symlinks|ignorecase"
                            r"|precomposeunicode)|remote\..+\.(?:url|fetch)|branch\..+\.(?:remote|merge|pushremote"
                            r"|rebase)", re.S)
# System and global config, system attributes and hooks are off, so only checked local config applies.
GIT_ENV = {"GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": os.devnull, "GIT_ATTR_NOSYSTEM": "1",
           "GIT_ALLOW_PROTOCOL": "file", "GIT_TERMINAL_PROMPT": "0"}
GIT_OPTIONS = ("--no-optional-locks", "--no-replace-objects", "-c", "core.fsmonitor=false",
               "-c", f"core.hooksPath={os.devnull}", "-c", "core.warnAmbiguousRefs=true")


def full_sha(value):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{40}", value) is not None


def git_command(*args):
    overrides = sorted(key for key in os.environ if key.startswith("GIT_"))
    if overrides:
        raise ValueError(f"Unset Git environment overrides: {', '.join(overrides)}")
    return ["git", *GIT_OPTIONS, *args], dict(os.environ, **GIT_ENV)


def git_bytes(cwd, *args, data=None):
    command, env = git_command(*args)
    result = subprocess.run(command, cwd=cwd, env=env, input=data, capture_output=True)
    if result.returncode:
        raise ValueError(f"git {' '.join(args)} failed in {cwd}: {os.fsdecode(result.stderr).strip()}")
    return result.stdout


def git(cwd, *args):
    return os.fsdecode(git_bytes(cwd, *args)).rstrip("\n")


class Objects:
    """Read raw Git objects one at a time and verify that each one hashes to its requested ID."""

    def __init__(self, cwd):
        command, env = git_command("cat-file", "--batch")
        self.process = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.process.stdin.close()
        self.process.stdout.close()
        self.process.wait()

    def read(self, oid, kind):
        self.process.stdin.write(oid + b"\n")
        self.process.stdin.flush()
        header = self.process.stdout.readline().split()
        if len(header) != 3 or header[:2] != [oid, kind] or not header[2].isdigit():
            raise ValueError(f"Missing Git {kind.decode()} {oid.decode()}")
        data = self.process.stdout.read(int(header[2]))
        if (self.process.stdout.read(1) != b"\n"
                or hashlib.sha1(b"%s %d\0%s" % (kind, len(data), data)).hexdigest().encode() != oid):
            raise ValueError(f"Git object does not match its ID: {oid.decode()}")
        return data

    def tree(self, oid):
        data, entries = self.read(oid, b"tree"), []
        while data:
            mode, rest = data.split(b" ", 1)
            name, rest = rest.split(b"\0", 1)
            entries.append((mode.rjust(6, b"0"), name, rest[:20].hex().encode()))
            data = rest[20:]
        return entries

    def root(self, commit):
        line = self.read(commit.encode("ascii"), b"commit").split(b"\n", 1)[0]
        if not re.fullmatch(rb"tree [0-9a-f]{40}", line):
            raise ValueError(f"Malformed commit: {commit}")
        return line[5:]


def check_root(path):
    if not path.is_absolute() or path.resolve(strict=True) != path:
        raise ValueError(f"Expected a literal canonical checkout path: {path}")
    if git(path, "rev-parse", "--show-toplevel") != str(path):
        raise ValueError(f"Not the root of the expected checkout: {path}")


def local_config(path):
    """Return repository-local config; reject any key that could run a command or redirect Git."""
    config = {}
    for entry in filter(None, git(path, "config", "--local", "--no-includes", "--list", "-z").split("\0")):
        key, _, value = entry.partition("\n")
        if not ALLOWED_CONFIG.fullmatch(key):
            raise ValueError(f"Unsupported local Git config {key} in {path}")
        config.setdefault(key, []).append(value)
    return config


def check_git_environment(path):
    # The trusted marker writer uses ordinary Git. Reject alternate histories before either view is used.
    local_config(path)
    if git(path, "rev-parse", "--show-object-format") != "sha1":
        raise ValueError(f"Only SHA-1 repositories are supported: {path}")
    common = Path(git(path, "rev-parse", "--path-format=absolute", "--git-common-dir"))
    objects = Path(git(path, "rev-parse", "--path-format=absolute", "--git-path", "objects"))
    if objects != common / "objects" or not stat.S_ISDIR(objects.lstat().st_mode):
        raise ValueError(f"Git objects must be a real directory in the repository: {path}")
    if git(path, "for-each-ref", "--format=%(refname)", "refs/replace/"):
        raise ValueError(f"Replacement refs are not supported: {path}")
    grafts = git(path, "rev-parse", "--path-format=absolute", "--git-path", "info/grafts")
    if os.path.lexists(grafts) or git(path, "rev-parse", "--is-shallow-repository") != "false":
        raise ValueError(f"Grafts and shallow history are not supported: {path}")


def check_clean(path):
    # Recursive status runs a submodule's own config, such as its clean filter, which nothing has checked.
    if any(entry.startswith("160000 ") for entry in git(path, "ls-files", "--stage", "-z").split("\0")):
        raise ValueError(f"Submodules are not supported: {path}")
    index = git(path, "ls-files", "-v", "-z").split("\0")
    if any(entry and entry[0] != "H" for entry in index):
        raise ValueError(f"Unexpected index flags in {path}")
    status = git(path, "status", "--porcelain=v1", "--untracked-files=all", "--ignore-submodules=none")
    if status:
        raise ValueError(f"Checkout index or worktree is not clean: {path}\n{status}")


def check_identity(path, head, branch=None):
    check_root(path)
    check_git_environment(path)
    if branch is not None and git(path, "symbolic-ref", "HEAD") != f"refs/heads/{branch}":
        raise ValueError(f"Expected branch {branch} in {path}")
    if (not full_sha(head) or git(path, "rev-parse", "--verify", "HEAD") != head
            or git(path, "cat-file", "-t", head) != "commit"):
        raise ValueError(f"Expected HEAD {head} in {path}")


def startup_path(relative):
    return relative.name in INSTRUCTION_NAMES or any(relative.is_relative_to(root) for root in STARTUP_PATHS)


def tree_entries(path, head, select=None):
    """Map each selected path in head's verified tree to (mode, object ID)."""
    entries = {}
    with Objects(path) as objects:
        pending = [(Path("."), objects.root(head))]
        while pending:
            parent, oid = pending.pop()
            for mode, name, child_oid in objects.tree(oid):
                relative = parent / os.fsdecode(name)
                if select is None or select(relative):
                    entries[relative] = (mode, child_oid)
                if mode == b"040000":
                    pending.append((relative, child_oid))
    return entries


def check_checkout_bytes(path, entries, scopes, *, startup, untracked=None):
    """Match the filesystem to Git tree entries without checkout filters or index stat data.

    Startup scopes allow only the repository's skills link; the full source check accepts tracked links whose
    target text equals the blob, unfollowed. An `untracked` list collects untracked entries without descending.
    """
    checked, regular, links, pending = set(), {}, {}, []
    for relative in scopes:
        for parent in reversed(relative.parents):
            if not (path / parent).is_dir() or (path / parent).is_symlink():
                if not os.path.lexists(path / parent) and relative not in entries:
                    break
                raise ValueError(f"Expected a real checkout directory: {path / parent}")
        else:
            pending.append(relative)
    while pending:
        relative = pending.pop()
        file = path / relative
        expected, oid = entries.get(relative, (None, None))
        try:
            mode = file.lstat().st_mode
        except FileNotFoundError:
            if expected is not None:
                raise ValueError(f"Missing checkout entry: {file}") from None
            continue
        checked.add(relative)
        if expected is None and relative != Path(".") and untracked is not None:
            untracked.append(relative)
        elif (expected == b"040000" or relative == Path(".")) and stat.S_ISDIR(mode):
            pending.extend(relative / child.name for child in file.iterdir()
                           if relative != Path(".") or child.name != ".git")
        elif expected in (b"100644", b"100755") and stat.S_ISREG(mode):
            if bool(mode & stat.S_IXUSR) != (expected == b"100755"):
                raise ValueError(f"Unexpected executable bit: {file}")
            regular[relative] = oid
        elif expected == b"120000" and stat.S_ISLNK(mode) and (not startup or relative == SKILLS_LINK):
            links[relative] = oid
        else:
            raise ValueError(f"Unexpected checkout entry or file type: {file}")
    if missing := entries.keys() - checked:
        raise ValueError(f"Missing checkout entry: {path / min(missing)}")

    # Verified raw objects: text conversions, smudge filters and stat-cache hits cannot define the evidence.
    with Objects(path) as objects:
        for relative, oid in sorted(links.items()):
            file = path / relative
            target = objects.read(oid, b"blob")
            if os.fsencode(os.readlink(file)) != target:
                raise ValueError(f"Unexpected link target: {file}")
            # The walk has already rejected symlinked parents, so the target text fixes the resolved directory.
            if startup and (target != b"../.agents/skills" or entries.get(SKILLS_TARGET, (None,))[0] != b"040000"):
                raise ValueError(f"Unexpected skills link target: {file}")
        for relative, oid in sorted(regular.items()):
            if (path / relative).read_bytes() != objects.read(oid, b"blob"):
                raise ValueError(f"Checkout bytes do not match the Git blob: {path / relative}")


def check_startup(path, head, approved_startup):
    if not full_sha(approved_startup) or git(path, "cat-file", "-t", approved_startup) != "commit":
        raise ValueError("Expected a full approved startup commit SHA")
    entries = tree_entries(path, approved_startup, startup_path)
    if tree_entries(path, head, startup_path) != entries:
        raise ValueError(f"Unexpected project startup files in {path}: startup tree differs from {approved_startup}")
    instructions = {relative for relative in entries if relative.name in INSTRUCTION_NAMES}
    check_checkout_bytes(path, entries, sorted(set(map(Path, STARTUP_PATHS)) | instructions), startup=True)
    # Untracked and ignored instruction files are context overlays, whatever the ignore rules say.
    for name in git(path, "ls-files", "-z", "--others").split("\0"):
        if Path(name).name in INSTRUCTION_NAMES:
            raise ValueError(f"Unexpected untracked instruction file: {path / name}")


def check_worktree(path, branch, head, approved_startup):
    check_identity(path, head, branch)
    check_startup(path, head, approved_startup)
    check_clean(path)


def commit_ref(path, ref):
    if git(path, "rev-parse", "--symbolic-full-name", ref) != ref:
        raise ValueError(f"Ambiguous ref: {ref}")
    sha = git(path, "show-ref", "--verify", "--hash", ref)
    if not full_sha(sha) or git(path, "cat-file", "-t", sha) != "commit":
        raise ValueError(f"Expected a direct commit ref: {ref}")
    return sha


def policy_commit(path):
    """Return the policy commit the project hooks load: refs/ddprof-policy/main, else canonical origin's main."""
    if git(path, "for-each-ref", "--format=%(refname)", POLICY_REF):
        return commit_ref(path, POLICY_REF)
    urls = local_config(path).get("remote.origin.url", [])
    if not urls or not all(CANONICAL_URL.fullmatch(url) for url in urls):
        raise ValueError(f"No verifiable policy ref: expected {POLICY_REF} or a canonical origin in {path}")
    return commit_ref(path, ORIGIN_MAIN)


def check_policy(path, policy):
    if not full_sha(policy) or policy_commit(path) != policy:
        raise ValueError(f"Expected trusted policy {policy} in {path}")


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


def marker_source(path, policy):
    """Write the policy commit's verified marker-writer bytes to stdout, without textconv or filters."""
    check_root(path)
    check_git_environment(path)
    check_policy(path, policy)
    entries = tree_entries(path, policy, lambda relative: relative in (MARKER_SCRIPT.parent, MARKER_SCRIPT))
    mode, oid = entries.get(MARKER_SCRIPT, (None, None))
    if mode not in (b"100644", b"100755"):
        raise ValueError(f"No regular {MARKER_SCRIPT} in policy {policy}")
    with Objects(path) as objects:
        sys.stdout.buffer.write(objects.read(oid, b"blob"))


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
    objects = git_dir / "objects"
    if (not stat.S_ISDIR(objects.lstat().st_mode) or os.path.lexists(objects / "info/alternates")
            or os.path.lexists(objects / "info/http-alternates")):
        raise ValueError(f"Disposable clones must own their objects: {path}")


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


def prepare_clone(source, head, policy, approved_startup=None, *, fixture=False):
    """Copy the selected commit, the trusted policy and the approved startup commit into a remote-less clone."""
    check_identity(source, head)
    check_clean(source)
    check_policy(source, policy)
    if approved_startup is not None and not full_sha(approved_startup):
        raise ValueError("Expected a full approved startup commit SHA")
    scratch = Path(tempfile.mkdtemp(prefix=FIXTURE_PREFIX if fixture else TEST_PREFIX))
    try:
        clone = scratch.resolve(strict=True) / "repo"
        git(source, "clone", "--no-local", "--no-checkout", "--", str(source), str(clone))
        check_disposable_clone(clone, fixture=fixture)
        # No remote: a Git command in the clone cannot update refs in the source checkout.
        git(clone, "remote", "remove", "origin")
        git(clone, "cat-file", "-e", f"{head}^{{commit}}")
        git(clone, "fetch", "--no-tags", "--", str(source), *{policy, approved_startup} - {None})
        git(clone, "update-ref", POLICY_REF, policy)
        check_policy(clone, policy)
        if approved_startup is not None:
            git(clone, "cat-file", "-e", f"{approved_startup}^{{commit}}")
        if fixture:
            git(clone, "switch", "--detach", head)
            worktree = fixture_worktree(clone)
            git(clone, "update-ref", FIXTURE_BASE, head)
            # Tools that default their base to origin/main (check-copyright.py) fail without this ref.
            git(clone, "update-ref", ORIGIN_MAIN, head)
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


def check_execution(execution, clone, head):
    """Match the writable S3 execution copy to the candidate, allowing only ignored untracked entries.

    Blobs, ignore rules and config come from the verified read-only issued clone, never the copy's `.git`.
    """
    if execution.resolve(strict=True) != execution:
        raise ValueError(f"Expected a literal canonical execution copy: {execution}")
    if execution.is_relative_to(clone) or clone.is_relative_to(execution):
        raise ValueError(f"The execution copy must be disjoint from the issued clone: {execution}")
    if (execution / ".git/HEAD").read_bytes() != f"{head}\n".encode():
        raise ValueError(f"Expected the execution copy detached at {head}: {execution}")
    extra = []
    check_checkout_bytes(execution, tree_entries(clone, head), (Path("."),), startup=False, untracked=extra)
    # check-ignore reads untracked per-directory ignore files and, unless excludesFile is set, the
    # sandbox-writable $HOME/.config/git/ignore; either could hide unreviewed sources.
    if hidden := [relative for relative in extra if relative.name == ".gitignore"]:
        raise ValueError(f"Unexpected untracked ignore file: {execution / min(hidden)}")
    names = b"".join(os.fsencode(relative) + b"\0" for relative in extra)
    command, env = git_command("-c", f"core.excludesFile={os.devnull}", "--git-dir", str(clone / ".git"),
                               "--work-tree", str(execution), "check-ignore", "-z", "--stdin")
    result = subprocess.run(command, cwd=execution, env=env, input=names, capture_output=True)
    if result.returncode not in (0, 1):  # 1 means that no path is ignored.
        raise ValueError(f"git check-ignore failed in {execution}: {os.fsdecode(result.stderr).strip()}")
    if unignored := set(names.split(b"\0")) - set(result.stdout.split(b"\0")):
        first = execution / os.fsdecode(min(unignored))
        raise ValueError(f"Unexpected untracked entry in the execution copy: {first}")


def check_s3(path, clone_id, head, policy, approved_startup, execution):
    if Path.cwd() != path:
        raise ValueError(f"Run the test from the literal clone directory: {path}")
    check_test_clone(path, clone_id, head, policy)
    check_identity(path, head)
    if git(path, "rev-parse", "--symbolic-full-name", "HEAD") != "HEAD":
        raise ValueError(f"Expected a detached test checkout: {path}")
    check_policy(path, policy)
    check_startup(path, head, approved_startup)
    check_checkout_bytes(path, tree_entries(path, head), (Path("."),), startup=False)
    check_clean(path)
    check_execution(execution, path, head)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="stage", required=True)
    for stage, fields in {
        "worktree": ("path", "branch", "head", "approved_startup"),
        "close": ("path", "branch", "base", "merge_base", "head", "policy"),
        "marker-source": ("path", "policy"),
        "fixture": ("head", "policy"),
        "clone-test": ("head", "policy", "approved_startup"),
        "checkout-test": ("path", "clone_id", "head", "policy"),
        "s3": ("path", "clone_id", "head", "policy", "approved_startup", "execution"),
    }.items():
        command = commands.add_parser(stage)
        for field in fields:
            command.add_argument(field, type=Path if field in ("path", "execution") else str)
    args = vars(parser.parse_args())
    stage = args.pop("stage")
    try:
        if stage in {"fixture", "clone-test"}:
            prepare_clone(Path.cwd(), **args, fixture=stage == "fixture")
        else:
            {"worktree": check_worktree, "close": check_close, "marker-source": marker_source,
             "checkout-test": checkout_test, "s3": check_s3}[stage](**args)
    except (ValueError, OSError) as error:
        parser.exit(1, f"{stage}: {error}\n")


if __name__ == "__main__":
    main()
