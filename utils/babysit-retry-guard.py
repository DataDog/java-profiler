#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Same-SHA retry guard for the babysit-pr watcher (step 2 of its loop).

Decides, from run state alone, whether rerunning a failed workflow run is safe.
Check-name dedupe cannot see a newer replacement run before it publishes a
check, and rerunning the older run would re-enter the shared concurrency
group and cancel that replacement. A candidate run blocks the retry when
its non-skipped job names overlap the failed run's — a job enters a
job-level group (the four CI Opt-In opt-ins) only when it runs, so
opt-in runs with disjoint jobs never share a group. Empty, skipped-only
or truncated job lists leave a run's groups unknown (a run-level group
like the baseline CI Run is held by the run itself, not its jobs) and
fail safe to `wait`. Prints one line starting
with `wait` or `retry` and exits 0 for either decision; a failed API call
exits 1 with the error on stderr — the caller then also skips the rerun
that poll.
"""

import argparse
import json
import os
import subprocess
import sys
from urllib.parse import quote


def non_skipped_jobs(repo, run_id):
    """Non-skipped job names of a run; None when the page cannot prove the
    full set. Only these names can enter a job-level concurrency group; an
    empty or unknown set hides whether the run holds a run-level group."""
    jobs = gh_api("repos/%s/actions/runs/%s/jobs?per_page=100" % (repo, run_id))
    if jobs.get("total_count", 0) > len(jobs.get("jobs", [])):
        return None
    return set(j["name"] for j in jobs["jobs"] if j.get("conclusion") != "skipped")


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
        # REST documents no closed status set, so anything not completed may
        # still publish fresh checks ("pending" occurs in the wild).
        if r["status"] != "completed"
        and r["event"] == "pull_request"
        and r["head_sha"] == sha
    ]

    where = "%s@%s" % (branch, sha[:8])
    if not active:
        print(
            "retry: no active run of workflow %s on %s; safe to rerun failed run %s"
            % (failed["name"], where, args.run)
        )
        return 0
    failed_jobs = non_skipped_jobs(args.repo, args.run)
    if not failed_jobs:
        # A run that failed before any job ran, or whose jobs page is
        # truncated, exposes no provable group: no active run is safe to race.
        run = active[0]
    else:
        run = None
        for r in active:
            jobs = non_skipped_jobs(args.repo, r["id"])
            # An empty or truncated candidate leaves its groups unknown —
            # a run-level group is held by the run, not its jobs — so wait.
            if jobs is None or not jobs or jobs & failed_jobs:
                run = r
                break
    if run is not None:
        print(
            "wait: run %s (%s) of workflow %s on %s supersedes failed run %s; not retrying"
            % (run["id"], run["status"], failed["name"], where, args.run)
        )
    else:
        print(
            "retry: no active run of workflow %s shares a concurrency group with failed run %s on %s"
            % (failed["name"], args.run, where)
        )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as err:  # one line on stderr, no traceback in agent output
        print("babysit-retry-guard: %s" % err, file=sys.stderr)
        sys.exit(1)
