# Copyright 2026, Datadog, Inc.

"""Test the tag watcher with GitHub Actions responses and a fake notifier."""

import io
import os
import sys
import time
import unittest
from contextlib import redirect_stdout
from http.client import IncompleteRead
from pathlib import Path
from unittest.mock import Mock, call, patch
from urllib.parse import parse_qs, urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import post_release_alert as sender
import watch_release as watcher

TAG = "v_1.53.0"
SHA = "6d63d0fb2fa442d0cddaed559148e131c15fbef4"
DRAFT = ".github/workflows/gh_release.yml"
ASSETS = ".github/workflows/update_assets.yml"
EPOCH = 1765400000  # fixed watch() start time for the timestamp floor


def rfc3339(epoch):
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(epoch))


def run(path, run_id, **overrides):
    return {"path": path, "id": run_id, "head_branch": TAG, "head_sha": SHA,
            "event": "push", "run_attempt": 1, "status": "completed",
            "created_at": rfc3339(EPOCH), **overrides}


def jobs(marker):
    return [{"name": "gh-release", "conclusion": "success",
             "steps": [{"name": "Complete job", "conclusion": "success"}]},
            {"name": "record-new-draft / alert", "conclusion": "success",
             "steps": [{"name": "Complete job", "conclusion": "success"},
                       {"name": "Release alert ready", "conclusion": marker}]}]


class WatchReleaseTest(unittest.TestCase):
    def setUp(self):
        self.log = io.StringIO()
        self.enterContext_compat(redirect_stdout(self.log))
        self.now = 0
        self.enterContext_compat(patch.object(watcher.time, "monotonic", lambda: self.now))
        self.enterContext_compat(patch.object(watcher.time, "time", lambda: EPOCH))
        # GitLab CI exports CI_PIPELINE_CREATED_AT for the job running this suite;
        # drop it so watch() anchors to the mocked clock unless a test sets it.
        self.enterContext_compat(patch.dict(os.environ))
        os.environ.pop("CI_PIPELINE_CREATED_AT", None)
        self.sleep = self.enterContext_compat(patch.object(watcher.time, "sleep", side_effect=self.advance))
        self.fetch = self.enterContext_compat(patch.object(watcher, "fetch"))
        self.notify = self.enterContext_compat(patch.object(watcher.subprocess, "run"))

    def enterContext_compat(self, manager):
        # The deployed notifier image uses Python 3.8.
        entered = manager.__enter__()
        self.addCleanup(manager.__exit__, None, None, None)
        return entered

    def advance(self, delay):
        self.now += delay

    def test_new_draft_alert_does_not_wait_for_failed_assets(self):
        draft = run(DRAFT, 11)
        pending = run(ASSETS, 22, status="in_progress")
        failed = run(ASSETS, 22, run_attempt=2, conclusion="failure")
        self.fetch.side_effect = [[draft, pending], jobs("success"), [draft, failed], jobs("success")]

        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.sleep.assert_called_once_with(60)
        self.assertEqual(self.notify.call_count, 2)
        for (args, kwargs), headline, instruction, run_id in zip(
                self.notify.call_args_list, ("Release draft recorded", "Release blocked"),
                ("Review and clean up the release notes", "rerun Update Release Assets"), (11, 22)):
            program, script, channel, message = args[0]
            self.assertEqual(program, "/opt/slack-notifier/venv/bin/python3")
            self.assertTrue(Path(script).samefile(Path(watcher.__file__).with_name("post_release_alert.py")))
            self.assertEqual(channel, "C07AM7GD8AG")
            self.assertEqual(kwargs, {"check": True, "timeout": 25})
            self.assertIn(f"<!channel> *{headline}: java-profiler {TAG}*", message)
            self.assertIn(instruction, message)
            self.assertIn(f"<https://github.com/DataDog/java-profiler/actions/runs/{run_id}|", message)
        first_request = self.fetch.call_args_list[0]
        self.assertEqual(parse_qs(urlsplit(first_request.args[0]).query),
                         {"branch": [TAG], "event": ["push"], "head_sha": [SHA], "per_page": ["100"]})
        self.assertEqual(self.fetch.call_args_list[1], call("/runs/11/attempts/1/jobs?per_page=100", "jobs"))
        self.assertEqual(self.fetch.call_args_list[3], call("/runs/22/attempts/2/jobs?per_page=100", "jobs"))
        self.assertIn("Do not publish while assets are missing", self.notify.call_args.args[0][3])

    def test_skipped_or_missing_marker_does_not_notify(self):
        # The recorder completed without a marker: a deliberate no-op, not a loss.
        recorder = [{"name": "record-blocked-draft / alert", "conclusion": "success",
                     "steps": [{"name": "Complete job", "conclusion": "success"}]}]
        self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)], jobs("skipped"), recorder]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.notify.assert_not_called()
        self.sleep.assert_not_called()

    def test_incomplete_marker_or_alert_job_fails_watch_without_pinging(self):
        cases = (jobs("failure"), jobs("cancelled"),
                 [{"name": "record-new-draft / alert", "conclusion": "timed_out"}],
                 [{"name": "record-new-draft / alert", "conclusion": "cancelled"}])
        for failed in cases:
            with self.subTest(failed=failed):
                self.log.truncate(0)
                self.log.seek(0)
                self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)], failed, []]
                self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
                self.notify.assert_not_called()
                self.assertIn("GitHub did not finish recording the release alert:", self.log.getvalue())
                self.assertIn("https://github.com/DataDog/java-profiler/actions/runs/11", self.log.getvalue())

    def test_failed_draft_lookup_alerts_without_claiming_release_is_blocked(self):
        for conclusion in ("failure", "timed_out"):
            with self.subTest(conclusion=conclusion):
                self.notify.reset_mock()
                steps = jobs("skipped")
                steps[1]["steps"].append({"name": "Find release draft", "conclusion": conclusion})
                self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)], jobs("skipped"), steps]
                self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
                self.notify.assert_called_once()
                message = self.notify.call_args.args[0][3]
                self.assertIn("<!channel> *Release status unverified:", message)
                self.assertIn("could not verify whether the release is still a draft", message)
                self.assertIn("<https://github.com/DataDog/java-profiler/actions/runs/22|View failed workflow>", message)
                self.assertNotIn("Release blocked", message)

    def test_recorder_failure_before_lookup_alerts_unverified(self):
        # Pins the fallback branch: the assets recorder job failed before the lookup
        # step ran, so no job carries a completed Find release draft step.
        self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)], jobs("success"),
                                  [{"name": "record-blocked-draft / alert", "conclusion": "failure",
                                    "steps": []}]]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.assertEqual(self.notify.call_count, 2)
        message = self.notify.call_args.args[0][3]
        self.assertIn("<!channel> *Release status unverified:", message)
        self.assertIn("<https://github.com/DataDog/java-profiler/actions/runs/22|View failed workflow>", message)
        self.assertNotIn("Release blocked", message)

    def test_filters_unrelated_runs_and_checks_latest_attempt(self):
        self.fetch.side_effect = [[run(DRAFT, 11), run(DRAFT, 12), run(DRAFT, 12, run_attempt=2),
                                   run(DRAFT, 13, event="workflow_dispatch"),
                                   run(DRAFT, 14, head_sha="0" * 40),
                                   run(ASSETS, 22), run(ASSETS, 23, head_branch="v_1.54.0"),
                                   run(".github/workflows/ci.yml", 24)], jobs("skipped"), jobs("skipped")]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.assertEqual(self.fetch.call_args_list[1:],
                         [call("/runs/12/attempts/2/jobs?per_page=100", "jobs"),
                          call("/runs/22/attempts/1/jobs?per_page=100", "jobs")])
        self.notify.assert_not_called()

    def test_ignores_runs_from_an_earlier_push_of_the_same_tag(self):
        # A re-pushed tag lists the earlier push's completed runs, whose created_at
        # predates the floor by more than the tolerated mirror/scheduling gap.
        stale = run(DRAFT, 11, created_at=rfc3339(EPOCH - watcher.RUN_CLOCK_GRACE - 1))
        self.fetch.side_effect = [[stale, run(ASSETS, 22, created_at=rfc3339(EPOCH - watcher.RUN_CLOCK_GRACE - 1))], [], []]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
        self.notify.assert_not_called()
        self.assertIn("no terminal result verified", self.log.getvalue())

    def test_accepts_runs_created_exactly_at_the_floor(self):
        # Pins the strict comparison: only runs created strictly before the floor
        # belong to the earlier push, so `<` must not regress to `<=`.
        boundary = run(DRAFT, 11, created_at=rfc3339(EPOCH - watcher.RUN_CLOCK_GRACE))
        self.fetch.side_effect = [[boundary, run(ASSETS, 22, created_at=rfc3339(EPOCH - watcher.RUN_CLOCK_GRACE))],
                                  jobs("success"), jobs("success")]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.assertEqual(self.notify.call_count, 2)

    def test_pipeline_creation_anchors_the_floor(self):
        # A watcher queued long after the push still accepts a run created before the
        # pipeline (mirror latency) but inside the grace: the floor follows
        # CI_PIPELINE_CREATED_AT, not the job start. A job-start anchor at EPOCH
        # would reject a run stamped EPOCH - 5300 as older than its 30-minute grace.
        recent = run(DRAFT, 11, created_at=rfc3339(EPOCH - 5300))
        with patch.dict(os.environ, {"CI_PIPELINE_CREATED_AT": rfc3339(EPOCH - 3600)}):
            self.fetch.side_effect = [[recent, run(ASSETS, 22, created_at=rfc3339(EPOCH - 5300))],
                                      jobs("success"), jobs("success")]
            self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.assertEqual(self.notify.call_count, 2)

    def test_malformed_pipeline_timestamp_falls_back_to_job_start(self):
        for value in ("not-a-timestamp", "2026-13-45T99:99:99Z"):
            with self.subTest(value=value):
                self.now = 0
                self.log.seek(0)
                self.log.truncate()
                self.notify.reset_mock()
                self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)], jobs("success"), jobs("success")]
                with patch.dict(os.environ, {"CI_PIPELINE_CREATED_AT": value}):
                    self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
                self.assertEqual(self.notify.call_count, 2)

    def test_offsetless_pipeline_timestamp_does_not_anchor_the_floor(self):
        # A timestamp without a UTC offset must not anchor the floor: naive parsing
        # yields a timezone-dependent floor that would accept this stale run in UTC.
        stale = run(DRAFT, 11, created_at=rfc3339(EPOCH - 5000))
        self.fetch.side_effect = [[stale, run(ASSETS, 22, created_at=rfc3339(EPOCH - 5000))], [], []]
        # Cleanups run LIFO: the environment patch restores TZ first, then tzset
        # reapplies the host zone to the C runtime.
        self.addCleanup(time.tzset)
        self.enterContext_compat(patch.dict(os.environ, {"CI_PIPELINE_CREATED_AT": rfc3339(EPOCH - 7200).replace("Z", ""),
                                                         "TZ": "UTC"}))
        time.tzset()
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
        self.notify.assert_not_called()

    def test_accepts_runs_created_shortly_before_the_watcher_started(self):
        recent = run(DRAFT, 11, created_at=rfc3339(EPOCH - 60))
        self.fetch.side_effect = [[recent, run(ASSETS, 22, created_at=rfc3339(EPOCH - 60))],
                                  jobs("success"), jobs("success")]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.assertEqual(self.notify.call_count, 2)

    def test_retries_failed_api_requests_without_reposting(self):
        runs = [run(DRAFT, 11), run(ASSETS, 22)]
        for list_error, jobs_error in ((TimeoutError(), OSError()), (IncompleteRead(b""), IncompleteRead(b""))):
            with self.subTest(list_error=type(list_error), jobs_error=type(jobs_error)):
                self.now = 0
                self.log.seek(0)
                self.log.truncate()
                self.sleep.reset_mock()
                self.notify.reset_mock()
                self.fetch.side_effect = [list_error, runs, jobs_error, jobs("success"), runs, jobs("success")]
                self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
                self.assertEqual(self.sleep.call_args_list, [call(60), call(60)])
                self.assertEqual(self.notify.call_count, 2)
                self.assertIn("Could not read GitHub release runs", self.log.getvalue())
                self.assertIn("Could not read jobs for run 11", self.log.getvalue())

    def test_deadline_does_not_report_a_pending_workflow_as_failed(self):
        self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22, status="queued")], jobs("success"), []]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=70), 1)
        self.assertEqual(self.sleep.call_args_list, [call(60), call(10)])
        self.notify.assert_called_once()
        self.assertIn("no terminal result verified for update_assets.yml", self.log.getvalue())

    def test_failed_draft_creation_is_not_a_successful_noop(self):
        # rkennke's rerun scenario: creation failed (or the rerun skipped the alert
        # job), so the latest attempt carries neither a marker nor an alert record.
        # The watcher must not report success; cancelled and timed_out creations
        # fail the same way.
        for conclusion in ("failure", "cancelled", "timed_out"):
            with self.subTest(conclusion=conclusion):
                self.now = 0
                self.log.seek(0)
                self.log.truncate()
                self.notify.reset_mock()
                self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)],
                                          [{"name": "gh-release", "conclusion": conclusion}],
                                          jobs("success")]
                self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
                self.assertIn("GitHub draft creation failed:", self.log.getvalue())
                # Only the assets workflow's blocked-draft alert fires; the draft workflow
                # must not notify after a failed creation.
                messages = [call.args[0][3] for call in self.notify.call_args_list]
                self.assertEqual(len(messages), 1)
                self.assertIn("Release blocked", messages[0])
                self.assertNotIn("Release draft recorded", messages[0])

    def test_cancelled_before_recorder_is_not_a_successful_noop(self):
        # The run was cancelled after the release work succeeded but before the
        # alert job started, so the attempt has neither a marker nor an alert job
        # disposition; the same holds for the assets workflow after its failure.
        self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)],
                                  [{"name": "gh-release", "conclusion": "success"}],
                                  [{"name": "update-assets-and-release", "conclusion": "failure"}]]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
        self.assertEqual(self.log.getvalue().count("GitHub did not finish recording the release alert:"), 2)

    def test_skipped_caller_names_are_deliberate_noops(self):
        # A skipped reusable-workflow caller is reported under the caller name
        # without the " / alert" suffix; a healthy release must not fail.
        self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)],
                                  [{"name": "gh-release", "conclusion": "success"},
                                   {"name": "record-new-draft", "conclusion": "skipped"}],
                                  [{"name": "update-assets-and-release", "conclusion": "success"},
                                   {"name": "record-blocked-draft", "conclusion": "skipped"}]]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 0)
        self.notify.assert_not_called()

    def test_cancelled_run_does_not_treat_a_skipped_caller_as_a_noop(self):
        # In a cancelled run a skipped entry no longer proves the skip was
        # deliberate, so the watch must not report success.
        self.fetch.side_effect = [[run(DRAFT, 11, conclusion="cancelled"), run(ASSETS, 22)],
                                  [{"name": "gh-release", "conclusion": "success"},
                                   {"name": "record-new-draft", "conclusion": "skipped"}],
                                  jobs("success")]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
        self.assertIn("GitHub did not finish recording the release alert:", self.log.getvalue())

    def test_notifier_failure_keeps_both_links_and_does_not_retry(self):
        self.fetch.side_effect = [[run(DRAFT, 11), run(ASSETS, 22)], jobs("success"), jobs("success")]
        self.notify.side_effect = [watcher.subprocess.TimeoutExpired("post_release_alert.py", 25), Mock()]
        self.assertEqual(watcher.watch(TAG, SHA, deadline=180), 1)
        self.assertEqual(self.notify.call_count, 2)
        for run_id in (11, 22):
            self.assertIn(f"https://github.com/DataDog/java-profiler/actions/runs/{run_id}", self.log.getvalue())
        self.assertIn("Slack notifier did not complete successfully", self.log.getvalue())

    def test_invalid_tag_or_sha_do_not_fetch(self):
        for tag, sha in (("v_1.53.0-SNAPSHOT", SHA), ("v_1.53.0<!here>", SHA), (TAG, "abc")):
            with self.subTest(tag=tag, sha=sha), patch.dict(watcher.os.environ,
                    {"CI_COMMIT_TAG": tag, "CI_COMMIT_SHA": sha}):
                self.assertEqual(watcher.main(), 1)
        self.fetch.assert_not_called()
        self.notify.assert_not_called()


class PostReleaseAlertTest(unittest.TestCase):
    def test_slack_api_rejection_is_a_failure_even_on_http_success(self):
        notifier = Mock()
        client = notifier.SlackClient.return_value
        for reply, status in (({"ok": True}, 0), ({"ok": False, "error": "not_in_channel"}, 1),
                              (OSError("request contains private data"), 1)):
            with self.subTest(status=status, reply=reply), patch.dict(sys.modules,
                    {"slack_notifier.postmessage": notifier}), patch("sys.stderr", new_callable=io.StringIO) as log:
                client.api_call.reset_mock()
                client.api_call.side_effect = [reply]
                self.assertEqual(sender.post("C07AM7GD8AG", "test message"), status)
                notifier.ssm_parameter.assert_called_with("slack-notifier.slack_api_token")
                notifier.SlackClient.assert_called_with(notifier.ssm_parameter.return_value)
                client.api_call.assert_called_once_with("chat.postMessage", channel="C07AM7GD8AG", text="test message",
                                                       link_names=True, as_user=False, username="Gitlab CI",
                                                       icon_emoji=":gitlab:", timeout=10)
                self.assertNotIn("private data", log.getvalue())
                self.assertEqual(bool(log.getvalue()), bool(status))


if __name__ == "__main__":
    unittest.main()
