#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Claude Code PreToolUse hook: block Edit/Write/NotebookEdit into .knowledgebase/, which
only the cairn skills write. The policy is utils/knowledgebase-write-policy.py."""

import json
import os
import re
import subprocess
import sys

# git_out and the canonical policy-ref loader are copied in require-fresh-review.py,
# require-gradle-wrapper.py, protect-knowledgebase.py and babysit-pr.py
# (babysit-pr.py copies git_out only); change all four together.
# Only this hook falls back to the checkout's policy: it guards accidents, not a branch.
CANONICAL_URL = re.compile(
    r"(?:https://|ssh://git@|git@)github\.com[:/]datadog/java-profiler(?:\.git)?/?", re.I
)
POLICY_REF = "refs/ddprof-policy/main"
POLICY = "utils/knowledgebase-write-policy.py"
PATH_FIELDS = ("file_path", "notebook_path")


def read(top, rel):
    try:
        with open(os.path.join(top, rel), encoding="utf-8") as f:
            return f.read()
    except (OSError, ValueError):  # ValueError: not UTF-8
        return None


def git_out(args, cwd):
    res = subprocess.run(["git", *args], cwd=cwd, stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL)
    return res.stdout.decode(errors="replace").strip() if res.returncode == 0 else None


def canonical_remote(name, cwd):
    """True when every fetch URL of `name` (after insteadOf) is DataDog/java-profiler."""
    urls = [u for u in (git_out(["remote", "get-url", "--all", name], cwd) or "").splitlines() if u]
    return bool(urls) and all(CANONICAL_URL.fullmatch(u) for u in urls)


def trusted_policy_ref(cwd):
    """Qualified commit ref for executable policy: canonical remote main, else POLICY_REF."""
    remotes = (git_out(["remote"], cwd) or "").split()
    ordered = (["origin"] if "origin" in remotes else []) + sorted(r for r in remotes if r != "origin")
    for remote in ordered:
        ref = "refs/remotes/%s/main" % remote
        if canonical_remote(remote, cwd) and git_out(["rev-parse", "--verify", "--quiet",
                                                      ref + "^{commit}"], cwd):
            return ref
    if git_out(["rev-parse", "--verify", "--quiet", POLICY_REF + "^{commit}"], cwd):
        return POLICY_REF
    return None


def common_dir(path):
    return git_out(["rev-parse", "--path-format=absolute", "--git-common-dir"], path)


def checkout_of(path):
    """Top level of the checkout holding `path`, which need not exist yet."""
    d = path
    while not os.path.isdir(d):
        parent = os.path.dirname(d)
        if parent == d:
            return None
        d = parent
    return git_out(["rev-parse", "--show-toplevel"], d)


def repo_relative(path, top):
    """`path` relative to checkout `top`. On a case-insensitive file system `path` may spell
    the checkout root in another case than git reports; compare case-blind then."""
    rel = os.path.relpath(path, top)
    if rel.startswith(os.pardir):
        folded = os.path.relpath(path.lower(), top.lower())
        if not folded.startswith(os.pardir):
            return folded
    return rel


def main():
    try:
        payload = json.load(sys.stdin)
    except ValueError:
        return 0
    tool_input = payload.get("tool_input") or {}
    target = next((tool_input[f] for f in PATH_FIELDS if isinstance(tool_input.get(f), str)), "")
    if not target:
        return 0
    path = os.path.join(payload.get("cwd") or os.getcwd(), os.path.expanduser(target))
    # The literal path and the one behind any symlink: either may lead into .knowledgebase/.
    candidates = {os.path.normpath(path), os.path.realpath(path)}
    # Case-blind: on macOS's default file system `.KnowledgeBase/` is the same directory.
    if not any(".knowledgebase" in c.lower() for c in candidates):
        return 0  # most writes: skip the git calls below
    project = common_dir(os.environ.get("CLAUDE_PROJECT_DIR") or os.getcwd())
    for candidate in sorted(candidates):
        top = checkout_of(candidate)
        if not top or common_dir(top) != project:
            continue  # another repository, or not a git checkout: not this repo's policy
        # The rule comes from canonical upstream (never a fork origin), falling back to the
        # checkout's policy when no canonical ref carries it yet.
        policy_ref = trusted_policy_ref(top)
        source = (git_out(["show", policy_ref + ":" + POLICY], top) if policy_ref else None) or read(top, POLICY)
        if source is None:
            return 0  # neither has the policy yet
        # -I keeps the checkout root off sys.path, so planted stdlib-named files are not imported.
        res = subprocess.run([sys.executable, "-I", "-c", source], cwd=top,
                             input=repo_relative(candidate, top).encode(),
                             stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        if res.returncode == 2:
            print(res.stderr.decode(errors="replace").strip(), file=sys.stderr)
            return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
