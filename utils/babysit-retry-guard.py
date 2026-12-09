#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Same-SHA retry guard for the babysit-pr watcher (step 2 of its loop).

Decides, from run state alone, whether rerunning a failed workflow run is safe.
Check-name dedupe cannot see a newer replacement run before it publishes a
check, and rerunning the older run would re-enter the workflow's concurrency
group and cancel that replacement. Prints one line starting with `wait` or
`retry` and exits 0 for either decision; a failed API call exits 1 with the
error on stderr — the caller then also skips the rerun that poll.
"""

import argparse
import json
import os
import subprocess
import sys
from urllib.parse import quote

# REST run statuses; a run in either state will publish fresh checks.
ACTIVE = ("queued", "in_progress")


def gh_path():
    # The same resolution the babysit-pr loop applies to every gh call: the
    # dogbrew shim where it exists, bare gh otherwise. $GH overrides both.
    env = os.environ.get("GH")
    if env:
        return env
    shim = "/opt/dogbrew/shims/bin/gh"
    return shim if os.access(shim, os.X_OK) else "gh"


def gh_api(path):
    res = subprocess.run(
        [gh_path(), "api", path], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
    )
    if res.returncode != 0:
        raise RuntimeError("gh api %s failed: %s" % (path, res.stderr.strip()))
    return json.loads(res.stdout)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--run", required=True, help="failed workflow run id")
    parser.add_argument("--repo", default="datadog/java-profiler")
    args = parser.parse_args()
    if not args.run.isdigit():
        parser.error("--run must be a numeric run id")

    failed = gh_api("repos/%s/actions/runs/%s" % (args.repo, args.run))
    branch, sha = failed["head_branch"], failed["head_sha"]
    # One page of 100 recent runs: any active replacement is among the newest.
    # The branch is quoted: git allows '+', '#', '&' and '%' in names, and a
    # raw name would silently change the filter instead of failing the call.
    listing = gh_api(
        "repos/%s/actions/workflows/%s/runs?branch=%s&per_page=100"
        % (args.repo, failed["workflow_id"], quote(branch, safe=""))
    )
    active = [
        r
        for r in listing["workflow_runs"]
        if r["status"] in ACTIVE
        and r["event"] == "pull_request"
        and r["head_sha"] == sha
    ]

    where = "%s@%s" % (branch, sha[:8])
    if active:
        # An active run of this PR on this head SHA — its checks supersede the
        # failed run's. This includes the failed run itself being re-run by
        # someone else; rerunning it again would be refused or redundant.
        run = active[0]
        print(
            "wait: run %s (%s) of workflow %s on %s supersedes failed run %s; not retrying"
            % (run["id"], run["status"], failed["name"], where, args.run)
        )
    else:
        print(
            "retry: no queued or running run of workflow %s on %s; safe to rerun failed run %s"
            % (failed["name"], where, args.run)
        )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as err:  # one line on stderr, no traceback in agent output
        print("babysit-retry-guard: %s" % err, file=sys.stderr)
        sys.exit(1)
