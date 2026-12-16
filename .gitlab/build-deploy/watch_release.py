# Copyright 2026, Datadog, Inc.

"""Notify Slack of release alerts recorded by GitHub's tag-push workflows."""

import json
import os
import re
import subprocess
import time
from datetime import datetime
from http.client import HTTPException
from pathlib import Path
from urllib.parse import urlencode
from urllib.request import urlopen

REPO = "DataDog/java-profiler"
API = f"https://api.github.com/repos/{REPO}/actions"
CHANNEL = "C02RKV3A6CV"  # #java-profiler-lib; public, because the notifier
# token addresses only public channels (private ones read as channel_not_found)
NEW_DRAFT = "Release draft recorded"
BLOCKED = "Release blocked"
UNVERIFIED = "Release status unverified"
ALERT_INCOMPLETE = {"failure", "timed_out", "cancelled"}
# GitHub creates the tag's workflow runs at push time, which precedes this
# watcher's start by the mirror and runner-scheduling delay; tolerate that gap
# while excluding runs of an earlier push of the same tag. A tag re-pushed at
# the same commit within the window can still surface the earlier push's run,
# masking the current push's result with a stale alert or suppressing its
# alert; accepted: release tags are cut once by the release train, the worst
# case is advisory noise or one missed Slack ping, not a wrong release result.
RUN_CLOCK_GRACE = 30 * 60
# (Slack headline, reusable-workflow caller job) per watched workflow. GitHub
# lists a skipped caller under the caller name without the called job's name,
# so the disposition check matches both spellings from this one table.
WORKFLOWS = {
    ".github/workflows/gh_release.yml": (NEW_DRAFT, "record-new-draft"),
    ".github/workflows/update_assets.yml": (BLOCKED, "record-blocked-draft"),
}


def fetch(path, key):
    with urlopen(API + path, timeout=10) as response:
        return json.load(response)[key]


def latest_runs(runs, tag, sha, floor):
    latest = {}
    for run in runs:
        path = run.get("path")
        # A release tag can be deleted and re-pushed at the same commit; GitHub then
        # still lists the earlier push's runs with the same tag and SHA. Runs created
        # before the floor belong to an earlier push, so ignore them. Timestamps are
        # RFC3339 UTC with a Z suffix, so the strings compare lexicographically.
        if (path not in WORKFLOWS or run.get("event") != "push"
                or run.get("head_branch") != tag or run.get("head_sha") != sha
                or run.get("created_at", "") < floor):
            continue
        previous = latest.get(path)
        if previous is None or (run["id"], run["run_attempt"]) > (previous["id"], previous["run_attempt"]):
            latest[path] = run
    return latest


def post(tag, title, run_id):
    summary = f"https://github.com/{REPO}/actions/runs/{run_id}"
    if title == NEW_DRAFT:
        next_step = "Review and clean up the release notes now. CI publishes automatically after attaching the assets."
    elif title == BLOCKED:
        next_step = ("GitHub found the release still in draft after the asset job failed. If it is still blocked, "
                     "clean up the notes, fix the failure, and rerun Update Release Assets for this tag. "
                     "Do not publish while assets are missing.")
    else:
        next_step = ("The asset job failed and CI could not verify whether the release is still a draft. "
                     "Check the workflow details and the release status before publishing manually.")
    link = "View failed workflow" if title == UNVERIFIED else "Draft link and workflow details"
    message = f"<!channel> *{title}: java-profiler {tag}*\n{next_step}\n<{summary}|{link}>"
    print(f"{title}: {summary}", flush=True)
    try:
        notifier = Path(__file__).with_name("post_release_alert.py")
        subprocess.run(["/opt/slack-notifier/venv/bin/python3", str(notifier), CHANNEL, message],
                       check=True, timeout=25)
        return True
    except (OSError, subprocess.SubprocessError) as error:
        print(f"Slack notifier did not complete successfully ({type(error).__name__}).", flush=True)
        return False


def watch(tag, sha, deadline):
    # One run-list request per poll for both workflows. Keep the request rate below
    # GitHub's unauthenticated quota for a single watcher; a shared IP can still hit it.
    query = urlencode({"branch": tag, "event": "push", "head_sha": sha, "per_page": 100})
    # Anchor the floor to the pipeline creation so runner queue time and job retries
    # do not move the cutoff; fall back to the watcher start when the variable is
    # unset (only outside CI, where GitLab always defines it), unparseable, or
    # lacks a UTC offset.
    started = time.time()
    pipeline_created = os.environ.get("CI_PIPELINE_CREATED_AT")
    if pipeline_created:
        try:
            parsed = datetime.fromisoformat(pipeline_created.replace("Z", "+00:00"))
        except ValueError:
            parsed = None
        if parsed is None or parsed.tzinfo is None:
            # The later anchor rejects current-push runs after a long queue; keep the degradation visible.
            print("Ignoring CI_PIPELINE_CREATED_AT that is not a UTC timestamp; anchoring to the watcher start.", flush=True)
        else:
            started = parsed.timestamp()
    floor = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(started - RUN_CLOCK_GRACE))
    seen = set()
    alerts_ok = True
    while time.monotonic() < deadline:
        try:
            runs = latest_runs(fetch("/runs?" + query, "workflow_runs"), tag, sha, floor)
        except (HTTPException, OSError, ValueError, KeyError) as error:
            print(f"Could not read GitHub release runs ({type(error).__name__}); will retry.", flush=True)
            runs = {}
        for path, (title, caller) in WORKFLOWS.items():
            run = runs.get(path)
            if path in seen or not run or run.get("status") != "completed":
                continue
            run_id = run["id"]
            attempt = run["run_attempt"]
            try:
                jobs = fetch(f"/runs/{run_id}/attempts/{attempt}/jobs?per_page=100", "jobs")
            except (HTTPException, OSError, ValueError, KeyError) as error:
                print(f"Could not read jobs for run {run_id} ({type(error).__name__}); will retry.", flush=True)
                continue
            steps = [step for job in jobs for step in job.get("steps", [])]
            if any(step.get("name") == "Release alert ready" and step.get("conclusion") == "success" for step in steps):
                if not post(tag, title, run_id):
                    alerts_ok = False
            elif title == BLOCKED and (
                any(step.get("name") == "Find release draft"
                    and step.get("conclusion") in {"failure", "timed_out"} for step in steps)
                or any(job.get("name", "").endswith(" / alert")
                       and job.get("conclusion") in {"failure", "timed_out"}
                       and not any(step.get("name") == "Find release draft"
                                   and step.get("conclusion") == "success" for step in job.get("steps", []))
                       for job in jobs)):
                # A failed lookup is not a verified no-draft result; a recorder job
                # that failed before completing the lookup leaves the release state
                # unknown too. Cancelled runs keep falling through to the alert-
                # incomplete branch below.
                if not post(tag, UNVERIFIED, run_id):
                    alerts_ok = False
            elif any(job.get("name", "").endswith(" / alert") and job.get("conclusion") in ALERT_INCOMPLETE
                     for job in jobs) or any(step.get("name") == "Release alert ready"
                                             and step.get("conclusion") in ALERT_INCOMPLETE for step in steps):
                print(f"GitHub did not finish recording the release alert: https://github.com/{REPO}/actions/runs/{run_id}",
                      flush=True)
                alerts_ok = False
            elif title == NEW_DRAFT and not any(
                    job.get("name") == "gh-release" and job.get("conclusion") == "success" for job in jobs):
                # A draft run without a successful creation job is not a deliberate
                # no-op: the job failed, or the run ended before GitHub scheduled it.
                print(f"GitHub draft creation failed: https://github.com/{REPO}/actions/runs/{run_id}", flush=True)
                alerts_ok = False
            elif not any(
                    (job.get("name", "").endswith(" / alert") or job.get("name") == caller)
                    and job.get("conclusion") in {"skipped", "success"}
                    and (job.get("conclusion") != "skipped" or run.get("conclusion") != "cancelled")
                    for job in jobs):
                # The alert job never reported a disposition: the run was cancelled
                # before it could run or be skipped (creation failures are caught
                # above for the draft workflow). A skipped reusable-workflow caller
                # is listed under the caller name without the " / alert" suffix.
                print(f"GitHub did not finish recording the release alert: https://github.com/{REPO}/actions/runs/{run_id}",
                      flush=True)
                alerts_ok = False
            seen.add(path)
        if len(seen) == len(WORKFLOWS):
            return 0 if alerts_ok else 1
        time.sleep(max(0, min(60, deadline - time.monotonic())))
    missing = ", ".join(path.rsplit("/", 1)[-1] for path in WORKFLOWS if path not in seen)
    print(f"Stopped watching {tag}: no terminal result verified for {missing}.", flush=True)
    return 1


def main():
    tag = os.environ.get("CI_COMMIT_TAG", "")
    sha = os.environ.get("CI_COMMIT_SHA", "")
    if not re.fullmatch(r"v_[0-9]+\.[0-9]+\.[0-9]+", tag) or not re.fullmatch(r"[0-9a-f]{40}", sha):
        print("Expected a release tag and full commit SHA.")
        return 1
    return watch(tag, sha, time.monotonic() + 45 * 60)


if __name__ == "__main__":
    raise SystemExit(main())
