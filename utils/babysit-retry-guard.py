#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Same-SHA retry guard for the babysit-pr watcher (step 2 of its loop).

Decides, from run state alone, whether rerunning a failed workflow run is safe.
Check-name dedupe cannot see a newer replacement run before it publishes a
check, and rerunning the older run would re-enter the shared concurrency
group and cancel that replacement. A candidate blocks the retry when it
shares the failed run's event scope (PR-scoped for every pull_request*
event, branch-ref for push) and a job of the same caller failed in the
failed run and is still running in the candidate — matrix cells of one
caller share its job-level group (the four CI Opt-In opt-ins), a
job-level group is held only while the job runs, and rerun --failed
re-executes every job that neither succeeded nor was skipped — or when
the revision of the workflow file GitHub ran (the PR merge ref for
pull_request runs) declares a top-level group,
which the run itself holds, so even disjoint rerun jobs (rerun --failed)
cancel each other. Runs of another PR that share the branch name hold
their own PR-scoped group and never block, and neither does a PR run
block a push retry (the group templates differ). A candidate that has
not yet proven the failed caller un-admitted (no bare skipped entry, no
nested job — the pre-listing window), or that is missing any cell family
the caller carried (the missing family's cells may be about to start —
cell creation is a scheduling detail, not a guarantee), also fails safe
to `wait`, as do empty, skipped-only, completed-only or page-capped job
lists.
Prints one line starting with `wait` or `retry` and exits 0 for either
decision; a failed or timed-out API call exits 1 with the error on stderr —
the caller then also skips the rerun that poll.
"""

import argparse
import base64
import json
import os
import re
import subprocess
import sys
from urllib.parse import quote


def bare(name):
    """A job segment with its trailing parenthesised suffix (nested parens
    included) dropped; unbalanced text stands unchanged."""
    while name.endswith(")"):
        depth = 0
        for i in range(len(name) - 1, -1, -1):
            if name[i] == ")":
                depth += 1
            elif name[i] == "(":
                depth -= 1
                if depth == 0:
                    name = name[:i].rstrip()
                    break
        else:
            return name
    return name


def group_key(name):
    """The caller a job belongs to: matrix cells of one caller share its
    job-level concurrency group (every cell of test-asan holds
    pr-ci-optin-<pr>-asan), so jobs compare by caller — the segment before
    ' / '."""
    return bare(name.split(" / ")[0])


def run_jobs(repo, run_id):
    """Every job of a run, following pages — opt-in runs carry ~200 cells,
    more than one page. None when the page cap still leaves the list short
    (the set of groups is then unknown)."""
    jobs = []
    for page in range(1, 11):
        data = gh_api("repos/%s/actions/runs/%s/jobs?per_page=100&page=%d" % (repo, run_id, page))
        total = data.get("total_count")
        if total is None:
            return None
        jobs.extend(data.get("jobs", []))
        if len(jobs) >= total:
            return jobs
    return None


def event_scope(event):
    """The group's keying: PR number for every pull_request* event, the
    branch ref (github.ref) for everything else — push and manual
    dispatch share the branch group."""
    return "pr" if event.startswith("pull_request") else "ref"


def pr_numbers(run):
    """The run's PR numbers, skipping malformed entries."""
    numbers = set()
    for pr in run.get("pull_requests") or []:
        if isinstance(pr, dict) and isinstance(pr.get("number"), int):
            numbers.add(pr["number"])
    return numbers


def run_listing(repo, workflow_id, branch, sha):
    """Every run of the workflow on the branch at the head SHA, following
    pages — the head_sha filter narrows server-side, and pagination
    leaves no replacement invisible behind newer runs. None when the
    listing cannot be read completely."""
    runs = []
    for page in range(1, 11):
        data = gh_api(
            "repos/%s/actions/workflows/%s/runs?branch=%s&head_sha=%s&per_page=100&page=%d"
            % (repo, workflow_id, quote(branch, safe=""), sha, page)
        )
        total = data.get("total_count")
        if total is None:
            return None
        runs.extend(data.get("workflow_runs", []))
        if len(runs) >= total:
            return runs
    return None


def run_level_group(repo, run, sha):
    """True when the workflow revision GitHub ran declares a top-level
    concurrency group: the run itself holds it, so even disjoint rerun jobs
    of the same PR cancel each other. Pull-request runs execute the PR merge
    ref, where a file absent from the branch head can still exist (a branch
    predating the opt-in workflow), so that ref decides for pull-request runs
    and the branch head for every other event. The run payload carries no
    merge-commit SHA, so this reads the merge ref at poll time — the best
    available approximation of the executed revision. Fails safe (True) when the
    revision that ran cannot be read or carries no inline content (large
    blobs serve none). Detects the plain and quoted key forms."""
    path = run.get("path")
    if not path:
        return True
    ref = sha
    try:
        if run.get("event") not in ("push", "pull_request"):
            # Other events execute revisions the guard cannot name (e.g.
            # pull_request_target runs the base branch's workflow).
            return True
        if run.get("event") == "pull_request":
            # A fork run's payload carries no PR number, so the merge ref
            # it executed cannot be named — its run-level group is unknown.
            numbers = pr_numbers(run)
            # Several PRs share this branch: the payload order does not say
            # which merge ref ran, so no revision can be named.
            if len(numbers) != 1:
                return True
            ref = "refs/pull/%d/merge" % next(iter(numbers))
        blob = gh_api("repos/%s/contents/%s?ref=%s"
                      % (repo, quote(path, safe="/"), ref))
        text = blob.get("content") or ""
        if blob.get("encoding") == "base64":
            text = base64.b64decode(text).decode("utf-8", "replace")
        if not text.strip():
            return True
        text = text.lstrip("\ufeff")
        return re.search(r"(?m)^['\"]?concurrency['\"]?\s*:", text) is not None
    except Exception:
        return True


def gh_path():
    # The same resolution the babysit-pr loop applies to every gh call: the
    # dogbrew shim where it exists, bare gh otherwise. $GH overrides both.
    env = os.environ.get("GH")
    if env:
        return env
    shim = "/opt/dogbrew/shims/bin/gh"
    return shim if os.access(shim, os.X_OK) else "gh"


# A stalled gh (network black hole, hung proxy) would otherwise block the
# babysit-pr poll loop, which runs the guard synchronously before a rerun.
GH_TIMEOUT_SECONDS = 60


def gh_api(path):
    try:
        res = subprocess.run(
            [gh_path(), "api", path], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True, timeout=GH_TIMEOUT_SECONDS
        )
    except subprocess.TimeoutExpired:
        raise RuntimeError("gh api %s timed out after %ds" % (path, GH_TIMEOUT_SECONDS))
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
    # The head_sha filter narrows server-side and pagination reads the
    # listing whole. The branch is quoted: git allows '+', '#', '&' and '%'
    # in names, and a raw name would silently change the filter instead of
    # failing the call. An unreadable listing leaves the replacements
    # unknown, so the guard fails safe.
    listing = run_listing(args.repo, failed["workflow_id"], branch, sha)
    if listing is None:
        print(
            "wait: the run listing for workflow %s on %s is unreadable; not retrying"
            % (failed["name"], args.run)
        )
        return 0
    active = [
        r
        for r in listing
        # REST documents no closed status set, so anything not completed may
        # still publish fresh checks ("pending" occurs in the wild). The
        # group template keys on the PR number for pull_request runs and
        # on the branch ref for every other event (push and manual
        # dispatch share the branch group), so only runs of the failed
        # run's scope can share its group.
        if r["status"] != "completed"
        and event_scope(r["event"]) == event_scope(failed["event"])
        and r["head_sha"] == sha
    ]

    where = "%s@%s" % (branch, sha[:8])
    failed_prs = pr_numbers(failed)
    # For pull_request runs, a run of another PR that shares the branch name
    # and SHA holds its own PR-scoped group (the group embeds the PR number);
    # a payload without PR numbers cannot be excluded, so such runs stay
    # candidates. Push runs hold the branch-ref group and all of them match.
    same_pr = [r for r in active if event_scope(failed["event"]) != "pr"
               or not failed_prs or not pr_numbers(r)
               or failed_prs & pr_numbers(r)]
    if not same_pr:
        print(
            "retry: no active run of workflow %s on %s shares failed run %s's "
            "concurrency scope (active runs of other PRs: %d); safe to rerun"
            % (failed["name"], where, args.run, len(active))
        )
        return 0
    # rerun --failed re-executes every job that neither succeeded nor was
    # skipped (failure, cancelled, timed_out, startup_failure). A skipped
    # job needs no entry of its own: a failed-dependency skip reruns, but
    # its failed upstream carries the same "caller / callee" prefix, so
    # the caller group is already in failed_keys; a label-gated top-level
    # skip (bare name, no prefix) re-evaluates the false gate and never
    # reruns.
    failed_keys = set()
    failed_families = {}
    failed_jobs = run_jobs(args.repo, args.run)
    if failed_jobs is not None:
        failed_keys = {group_key(j["name"]) for j in failed_jobs
                       if j.get("conclusion") not in ("success", "skipped")}
        # Keep every cell family for callers the rerun can re-execute,
        # including cells skipped because an upstream job failed. A caller
        # that succeeded or was skipped throughout never re-enters its group
        # on a rerun --failed, so its families cannot collide and waiting on
        # them would only delay a safe retry (a Release-only candidate still
        # setting up must not hold back an ASan retry).
        for j in failed_jobs:
            caller = group_key(j["name"])
            if caller not in failed_keys:
                continue
            segments = j["name"].split(" / ")
            if len(segments) == 2 and segments[1].rstrip().endswith(")"):
                failed_families.setdefault(caller, set()).add(bare(segments[1]))
    run = None
    if failed_keys:
        for r in same_pr:
            jobs = run_jobs(args.repo, r["id"])
            if jobs is None:
                run = r
                break
            # A job-level group is held only while the job runs, so only the
            # candidate's not-yet-completed jobs can collide — except a
            # caller whose setup jobs are all visible and complete but whose
            # cells are not created yet: the matrix is still being
            # materialised, the cells are coming, and the group stays held.
            # Cells are the caller's two-segment matrix-suffixed jobs; its
            # setup ("caller / cache-jdks / …", "caller / filter-…") is
            # three-segment or unsuffixed. An empty or skipped-only set
            # leaves the groups unknown — a run-level group is held by the
            # run, not its jobs — so wait either way.
            active_keys = {group_key(j["name"]) for j in jobs
                           if j.get("status") != "completed" and j.get("conclusion") != "skipped"}
            nested = {group_key(j["name"]) for j in jobs if " / " in j["name"]}
            # Skipped cells do not count: a skipped job never ran, and the
            # caller is only proven materialised once a cell that runs
            # exists — relying on glibc cells materialising before musl
            # skips (their needs chains differ) would tie safety to a
            # scheduling detail, not a guarantee.
            cells = {group_key(j["name"]) for j in jobs
                     if j.get("conclusion") != "skipped"
                     and len(j["name"].split(" / ")) == 2
                     and j["name"].split(" / ")[1].rstrip().endswith(")")}
            active_keys |= nested - cells
            # A failed caller the candidate never names is unknown
            # admission: in the pre-listing window neither its bare
            # not-admitted entry (conclusion skipped) nor its first nested
            # job has appeared, so the cells it would run cannot be ruled
            # out — wait. Only a bare entry with conclusion skipped (never
            # admitted) or success (fuzz finished), or a nested family,
            # proves the caller holds nothing.
            bare_done = {group_key(j["name"]) for j in jobs
                         if " / " not in j["name"]
                         and j.get("conclusion") in ("skipped", "success")}
            unknown = failed_keys - bare_done - nested
            # A discharged-looking caller still blocks while any cell
            # family it carried in the failed run has no entry here:
            # cell creation is a scheduling detail, not a guarantee, and
            # the missing family's cells may be about to start (any
            # entry — skipped included — proves the family materialised).
            family_gaps = set()
            for caller, wanted in failed_families.items():
                if caller in bare_done:
                    continue  # proven not admitted: it carries no families
                listed = {bare(j["name"].split(" / ")[1]) for j in jobs
                          if group_key(j["name"]) == caller
                          and len(j["name"].split(" / ")) == 2}
                if wanted - listed:
                    family_gaps.add(caller)
            if not active_keys or unknown or family_gaps or active_keys & failed_keys:
                run = r
                break
        if run is None and same_pr and run_level_group(args.repo, failed, sha):
            run = same_pr[0]
    else:
        # A run that failed before any job ran exposes no provable group:
        # no active run is safe to race.
        run = same_pr[0]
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
