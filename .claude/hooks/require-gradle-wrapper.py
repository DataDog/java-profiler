#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Claude Code PreToolUse hook: block commands that run gradlew directly instead of
through .claude/commands/build-and-summarize. The policy is utils/gradle-command-policy.py."""

import base64
import json
import os
import re
import subprocess
import sys

# git_out and the canonical policy-commit loader are copied in require-fresh-review.py,
# require-gradle-wrapper.py, protect-knowledgebase.py, .githooks/pre-push, and
# utils/review-marker.py (babysit-pr.py copies git_out only); change all copies together.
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
POLICY_FETCH = "git fetch https://github.com/DataDog/java-profiler.git main:" + POLICY_REF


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
    """(commit_oid, fetch_hint) for executable policy.
    Prefers exact POLICY_REF over canonical remote main so an explicit recovery fetch wins."""
    remotes = (git_out(["remote"], cwd) or "").split()
    ordered = (["origin"] if "origin" in remotes else []) + sorted(r for r in remotes if r != "origin")
    canonical = [r for r in ordered if canonical_remote(r, cwd)]
    hint = ("git fetch %s main:refs/remotes/%s/main" % (canonical[0], canonical[0])
            if canonical else POLICY_FETCH)
    oid = exact_commit(POLICY_REF, cwd)
    if oid:
        return oid, hint
    for remote in canonical:
        oid = exact_commit("refs/remotes/%s/main" % remote, cwd)
        if oid:
            return oid, hint
    return None, hint


def main():
    try:
        payload = json.load(sys.stdin)
    except ValueError:
        return 0
    command = payload.get("tool_input", {}).get("command", "")
    if "gradlew" not in command:
        return 0  # most commands: skip the git calls below
    project = os.environ.get("CLAUDE_PROJECT_DIR") or os.getcwd()
    top = git_out(["rev-parse", "--show-toplevel"], payload.get("cwd") or os.getcwd())
    common = top and git_out(["rev-parse", "--path-format=absolute", "--git-common-dir"], top)
    if not common or common != git_out(["rev-parse", "--path-format=absolute",
                                        "--git-common-dir"], project):
        return 0  # another repository, or not a git checkout: not this repo's policy
    # Canonical upstream's policy, never the checkout's or a fork's: branch/fork may be untrusted.
    commit, hint = trusted_policy_commit(top)
    if commit is None:
        print("Blocked gradlew: canonical policy ref is missing; fetch it first (%s)."
              % hint, file=sys.stderr)
        return 2
    source = git_out(["show", commit + ":utils/gradle-command-policy.py"], top)
    if source is None:
        return 0  # canonical ref exists at a pre-gate commit lacking the policy
    # -I keeps the checkout root off sys.path, so planted stdlib-named files are not imported.
    res = subprocess.run([sys.executable, "-I", "-c", source], cwd=top, input=command.encode(),
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if res.returncode != 2:
        return 0
    print(res.stderr.decode(errors="replace").strip(), file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())
