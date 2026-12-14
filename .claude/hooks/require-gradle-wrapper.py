#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Claude Code PreToolUse hook: block commands that run gradlew directly instead of
through .claude/commands/build-and-summarize. The policy is utils/gradle-command-policy.py."""

import json
import os
import re
import subprocess
import sys

# git_out and the canonical policy-ref loader are copied in require-fresh-review.py,
# require-gradle-wrapper.py, protect-knowledgebase.py and babysit-pr.py
# (babysit-pr.py copies git_out only); change all four together.
CANONICAL_URL = re.compile(
    r"(?:https://|ssh://git@|git@)github\.com[:/]datadog/java-profiler(?:\.git)?/?", re.I
)
POLICY_REF = "refs/ddprof-policy/main"
POLICY_FETCH = "git fetch https://github.com/DataDog/java-profiler.git main:" + POLICY_REF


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
    ref = trusted_policy_ref(top)
    if ref is None:
        print("Blocked gradlew: canonical policy ref is missing; fetch it first (%s)."
              % POLICY_FETCH, file=sys.stderr)
        return 2
    source = git_out(["show", ref + ":utils/gradle-command-policy.py"], top)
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
