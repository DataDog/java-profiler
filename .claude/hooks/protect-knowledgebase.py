#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Claude Code PreToolUse hook: block Edit/Write/NotebookEdit into .knowledgebase/, which
only the cairn skills write. The policy is utils/knowledgebase-write-policy.py."""

import base64
import json
import os
import re
import subprocess
import sys

# git_out and the canonical policy-commit loader are copied in require-fresh-review.py,
# require-gradle-wrapper.py, protect-knowledgebase.py, .githooks/pre-push, and
# utils/review-marker.py (babysit-pr.py copies git_out only); change all copies together.
# Only this hook falls back to the checkout's policy: it guards accidents, not a branch.
CANONICAL_URL = re.compile(
    r"(?:https://github\.com/|ssh://git@github\.com/|git@github\.com:)"
    r"datadog/java-profiler(?:\.git)?/?",
    re.I | re.A,
)
SANDBOX_PROXY_GITHUB = re.compile(
    r"https://code-gen-sandbox\.datadog\.com/github\.com/datadog/java-profiler(?:\.git)?/?",
    re.I | re.A,
)
SANDBOX_PROXY_GITHTTP = re.compile(
    r"https://code-gen-sandbox\.datadog\.com/githttp/[0-9]+/([A-Za-z0-9_-]+)/?",
    re.I | re.A,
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


def exact_commit(ref, cwd):
    """Commit OID for exact full `ref` (never resolves tags/short names), or None."""
    oid = git_out(["show-ref", "--verify", "--hash", ref], cwd)
    return git_out(["rev-parse", "--verify", "--quiet", oid + "^{commit}"], cwd) if oid else None


def canonical_sandbox_githttp(url):
    """True when `url` is a Bits Code /githttp/<org>/<base64url(repoID)> route for this repo."""
    m = SANDBOX_PROXY_GITHTTP.fullmatch(url)
    if not m:
        return False
    seg = m.group(1)
    try:
        raw = base64.urlsafe_b64decode(seg + "=" * (-len(seg) % 4))
    except ValueError:
        return False
    return (base64.urlsafe_b64encode(raw).decode("ascii").rstrip("=") == seg
            and raw.isascii()
            and raw.decode("ascii").lower() == "github.com/datadog/java-profiler")


def canonical_remote(name, cwd):
    """True when every fetch URL of `name` (after insteadOf) is canonical DataDog/java-profiler,
    or its Bits Code sandbox Git proxy when SANDBOX_IDENTITY is set."""
    urls = [u for u in (git_out(["remote", "get-url", "--all", name], cwd) or "").splitlines() if u]
    if not urls:
        return False
    in_sandbox = bool(os.environ.get("SANDBOX_IDENTITY"))
    for u in urls:
        if CANONICAL_URL.fullmatch(u):
            continue
        if in_sandbox and (SANDBOX_PROXY_GITHUB.fullmatch(u) or canonical_sandbox_githttp(u)):
            continue
        return False
    return True


def trusted_policy_commit(cwd):
    """Commit OID for executable policy: exact POLICY_REF first, else canonical remote main."""
    oid = exact_commit(POLICY_REF, cwd)
    if oid:
        return oid
    remotes = (git_out(["remote"], cwd) or "").split()
    ordered = (["origin"] if "origin" in remotes else []) + sorted(r for r in remotes if r != "origin")
    for remote in ordered:
        if canonical_remote(remote, cwd):
            oid = exact_commit("refs/remotes/%s/main" % remote, cwd)
            if oid:
                return oid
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
        policy_commit = trusted_policy_commit(top)
        source = (git_out(["show", policy_commit + ":" + POLICY], top)
                  if policy_commit else None) or read(top, POLICY)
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
