# Copyright 2026, Datadog, Inc.
"""Tests for utils/babysit_pr_policy.py and utils/babysit-pr.py (run by test_babysit_pr.sh)."""

import contextlib
import fcntl
import importlib.util
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import types
import unittest
import unittest.mock

UTILS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(UTILS)
sys.path.insert(0, UTILS)
import babysit_pr_policy as P  # noqa: E402


def load_cli():
    spec = importlib.util.spec_from_file_location("bscli", os.path.join(UTILS, "babysit-pr.py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m

# The operator and the fixture PR author share account id 1 (the babysitter's own
# account), so the author trust shortcut applies without a permission lookup.
SELF = 1
AUTHOR = {"login": "alice", "type": "User", "id": 1}
AUTHOR_ID = 1
WRITER = {"login": "bob", "type": "User", "id": 2}
STRANGER = {"login": "eve", "type": "User", "id": 3}
HEAD = "a" * 40


def base_state(**kw):
    st = {"deadline_at": 10_000, "expected_head": HEAD, "retried_runs": [], "bits_triggered": [],
          "bits_rerequested": [], "surfaced": [], "replied": [], "self_id": SELF,
          "comment_digests": {}, "previous_heads": []}
    st.update(kw)
    return st


def snap(**kw):
    s = {"pr": {"state": "open", "head": HEAD, "mergeable_state": "clean", "draft": False,
                "author": "alice", "author_id": 1, "base_ref": "main"},
         "check_runs": [{"name": "build", "status": "completed", "conclusion": "success"}],
         "statuses": [{"context": P.BITS_CONTEXT, "state": "success"}],
         "inline_comments": [], "reviews": [], "issue_comments": []}
    s.update(kw)
    return s


def trusted(user):
    # The operator is alice (account id 1): the PR-author shortcut applies to her own
    # account only; a third-party author is an ordinary commenter.
    return P.trust_of(user, 1, 1, "write" if (user or {}).get("login") == "bob" else "read", {42})


def sources(events):
    return sorted(e.get("source", e["key"]) for e in events)


def gha_run(name, conclusion=None, status="completed", run_id=5, job=1, started_at=None):
    r = {"name": name, "status": status,
         "details_url": "https://github.com/o/r/actions/runs/%d/job/%d" % (run_id, job),
         "app": {"id": 15368, "slug": "github-actions"}, "check_suite": {"id": 900 + run_id}}
    if started_at is not None:
        r["started_at"] = started_at
    if conclusion is not None:
        r["conclusion"] = conclusion
    return r


class PolicyTest(unittest.TestCase):
    def test_inflight_rerun_supersedes_completed(self):
        runs = [{"name": "t", "status": "completed", "conclusion": "failure", "started_at": "2"},
                {"name": "t", "status": "queued", "started_at": "1"}]
        self.assertEqual(list(P.dedupe_checks(runs).values())[0]["status"], "queued")
        self.assertEqual(P.ci_summary(runs, [])["state"], "pending")

    def test_skipped_check_never_masks_an_older_failure(self):
        # An unrelated-label event republishes the opt-in check as skipped; the newer
        # skipped result must not replace the older completed failure.
        runs = [gha_run("test-release / cell", "failure", run_id=5, job=1, started_at="1"),
                gha_run("test-release / cell", "skipped", run_id=6, job=2, started_at="2")]
        self.assertEqual(P.ci_summary(runs, [], ["test:release"])["state"], "red")

    def test_skipped_stands_when_it_is_the_sole_result(self):
        runs = [gha_run("t", "skipped", run_id=5, job=1)]
        self.assertEqual(P.ci_summary(runs, [])["state"], "green")

    def test_legacy_matrix_failure_is_covered_by_a_pending_same_cell_optin(self):
        callee = "test-linux-glibc-amd64 (21, release, regular)"
        runs = [gha_run("test-matrix / " + callee, "failure", run_id=5, job=1, started_at="2"),
                gha_run("test-release / " + callee, run_id=9, job=3, status="in_progress")]
        self.assertEqual(P.ci_summary(runs, [], ["test:release"])["state"], "pending")

    def test_legacy_matrix_failure_survives_an_older_optin_result(self):
        # The opt-in's completed success is OLDER than the legacy failure: the legacy
        # retry would not repeat coverage already in flight, so the failure stands.
        callee = "test-linux-glibc-amd64 (21, release, regular)"
        runs = [gha_run("test-matrix / " + callee, "failure", run_id=5, job=1, started_at="2"),
                gha_run("test-release / " + callee, "success", run_id=9, job=3, started_at="1")]
        self.assertEqual(P.ci_summary(runs, [], ["test:release"])["state"], "red")

    def test_setup_check_without_a_cell_suffix_never_transfers(self):
        runs = [gha_run("test-matrix / cache-jdks", "failure", run_id=5, job=1, started_at="1"),
                gha_run("test-release / cache-jdks", "success", run_id=9, job=3, started_at="2")]
        self.assertEqual(P.ci_summary(runs, [], ["test:release"])["state"], "red")

    def test_withdrawn_optin_label_stops_the_check_from_counting_red(self):
        runs = [gha_run("test-release / cell", "failure", run_id=5, job=1)]
        self.assertEqual(P.ci_summary(runs, [], ["test:asan"])["state"], "green")
        self.assertEqual(P.ci_summary(runs, [], ["test:asan"])["stale_optin"], ["test-release / cell"])
        # An unreadable label list keeps the check red but flags the staleness unknown.
        f = P.ci_summary(runs, [], None)["failing"][0]
        self.assertEqual((f["stale"], P.ci_summary(runs, [], None)["state"]), (None, "red"))

    def test_covered_by_optin_requires_the_same_actions_producer(self):
        # Only the GitHub Actions app that the opt-in workflow publishes through can
        # supersede a legacy matrix cell: a newer same-name result from another checks
        # app — or the same app id under a foreign slug — must not mask the failure.
        callee = "test-linux-glibc-amd64 (21, release, regular)"
        legacy = gha_run("test-matrix / " + callee, "failure", run_id=5, job=1, started_at="2")

        def newer(app):
            r = gha_run("test-release / " + callee, "success", run_id=9, job=3, started_at="3")
            r["app"] = app
            return r
        for app in ({"id": 999, "slug": "github-actions"}, {"id": 15368, "slug": "other-checks"}):
            self.assertEqual(P.ci_summary([legacy, newer(app)], [], ["test:release"])["state"], "red")
        self.assertEqual(P.ci_summary([legacy, newer({"id": 15368, "slug": "github-actions"})],
                                      [], ["test:release"])["state"], "green")

    def test_rerun_safe_refuses_an_ambiguous_pr_association(self):
        # A run associated with several PRs has an ambiguous original event: this PR's
        # labels cannot authorize its opt-in coverage.
        head = "a" * 40
        run = {"status": "completed", "conclusion": "failure", "head_sha": head,
               "workflow_id": 100, "run_started_at": "2",
               "pull_requests": [{"number": 1}, {"number": 2}]}
        self.assertFalse(P.rerun_safe(run, [], 1, head))

    def test_rerun_authorization_checks_each_failed_job(self):
        # rerun-failed-jobs re-executes the run's complete failed-job set, each job
        # gated on the ORIGINAL event's label snapshot: one withdrawn-label job
        # refuses the run's rerun; unreadable labels refuse the same way. `fuzz` is
        # itself label-gated (a plain job whose caller name is the key); `build` is
        # baseline coverage no label gates.
        self.assertTrue(P.rerun_authorized(["build", "test-release / cell"], ["test:release"]))
        self.assertFalse(P.rerun_authorized(["test-release / cell", "test-asan / cell"],
                                            ["test:release"]))
        self.assertFalse(P.rerun_authorized(["fuzz"], ["test:release"]))
        self.assertFalse(P.rerun_authorized(["test-asan / cell"], None))
        self.assertTrue(P.rerun_authorized([], ["test:release"]))
        self.assertTrue(P.rerun_authorized([], None))

    def test_rerun_safe_gates(self):
        head = "a" * 40
        run = {"status": "completed", "conclusion": "failure", "head_sha": head,
               "workflow_id": 100, "run_started_at": "2", "pull_requests": [{"number": 1}]}
        self.assertTrue(P.rerun_safe(run, [], 1, head))
        # A newer in-flight run of the same workflow holds the concurrency groups.
        newer = {"workflow_id": 100, "run_started_at": "3", "status": "in_progress"}
        self.assertFalse(P.rerun_safe(run, [newer], 1, head))
        # An OLDER in-flight run of the same workflow is itself superseded: no conflict.
        older = {"workflow_id": 100, "run_started_at": "1", "status": "queued"}
        self.assertTrue(P.rerun_safe(run, [older], 1, head))
        # Another workflow's in-flight run holds a different group.
        other = {"workflow_id": 200, "run_started_at": "3", "status": "in_progress"}
        self.assertTrue(P.rerun_safe(run, [other], 1, head))
        # Ownership: the run must name the watched PR; an empty list refuses.
        self.assertFalse(P.rerun_safe(dict(run, pull_requests=[]), [], 1, head))
        self.assertFalse(P.rerun_safe(dict(run, pull_requests=[{"number": 2}]), [], 1, head))
        self.assertFalse(P.rerun_safe(dict(run, pull_requests=None), [], 1, head))
        # Wrong head, cancelled, and unfinished runs refuse.
        self.assertFalse(P.rerun_safe(dict(run, head_sha="b" * 40), [], 1, head))
        self.assertFalse(P.rerun_safe(dict(run, conclusion="cancelled"), [], 1, head))
        self.assertFalse(P.rerun_safe(dict(run, status="in_progress"), [], 1, head))
        # An unresolvable workflow on either side refuses (fail safe).
        self.assertFalse(P.rerun_safe(dict(run, workflow_id=None),
                                      [{"workflow_id": None, "run_started_at": "3"}], 1, head))

    def test_dedupe_keeps_same_named_producers_independent(self):
        # Two different apps publishing the same display name: the newer success of one
        # must not discard the other app's completed failure.
        runs = [{"name": "build", "status": "completed", "conclusion": "failure",
                 "app": {"id": 1, "slug": "ci-a"}, "check_suite": {"id": 10}},
                {"name": "build", "status": "completed", "conclusion": "success", "started_at": "2",
                 "app": {"id": 2, "slug": "ci-b"}, "check_suite": {"id": 20}}]
        self.assertEqual(P.ci_summary(runs, [])["state"], "red")

    def test_newest_completed_wins(self):
        runs = [gha_run("t", "failure", started_at="1"), gha_run("t", "success", run_id=5, job=2, started_at="2")]
        self.assertEqual(P.ci_summary(runs, [])["state"], "green")

    def test_tie_keeps_earlier_run(self):
        runs = [gha_run("t", "failure", started_at="1"), gha_run("t", "success", run_id=5, job=2, started_at="1")]
        self.assertEqual(P.ci_summary(runs, [])["state"], "red")

    def test_mixed_producer_key_types_sort_stably(self):
        # A run without an app produces a None key part next to integer app ids.
        runs = [{"name": "b", "status": "completed", "conclusion": "failure"},
                gha_run("a", "success")]
        self.assertEqual(P.ci_summary(runs, [])["state"], "red")

    def test_status_renders_bounded_log(self):
        st = {"run_log": [{"t": "00:00", "tag": "CI", "fact": "f%d" % i} for i in range(P.LOG_ENTRIES + 5)],
              "status": "running", "started_hhmm": "00:00", "replied": [], "facts": {}}
        body = P.render_status(st, "00:00")
        self.assertIn("5 earlier entries", body)
        self.assertNotIn("· f4\n", body)
        self.assertIn("· f%d\n" % (P.LOG_ENTRIES + 4), body)

    def test_log_bound_is_exclusive(self):
        st = {"run_log": [{"t": "00:00", "tag": "CI", "fact": "f"}] * P.LOG_ENTRIES,
              "status": "running", "started_hhmm": "00:00", "replied": [], "facts": {}}
        self.assertNotIn("earlier entries", P.render_status(st, "00:00"))

    def test_status_body_is_bounded(self):
        # Oversized facts and stop reasons are truncated in the render; the complete
        # notes stay in state; the body never approaches GitHub's comment limit.
        st = {"run_log": [{"t": "00:00", "tag": "asked", "fact": "x" * 5000}]
                       * (P.LOG_ENTRIES + 20),
              "status": "stopped", "stopped_at": "01:00", "stop_reason": "y" * 5000,
              "replied": [], "facts": {}}
        body = P.render_status(st, "01:00")
        self.assertLessEqual(len(body), P.MAX_COMMENT_CHARS)
        self.assertNotIn("x" * 600, body)
        self.assertNotIn("y" * 600, body)
        self.assertEqual(len(st["run_log"]), P.LOG_ENTRIES + 20)

    def test_newest_status_per_context_wins(self):
        sts = [{"context": "dd-gitlab/x", "state": "failure", "updated_at": "1"},
               {"context": "dd-gitlab/x", "state": "success", "updated_at": "2"},
               {"context": P.BITS_CONTEXT, "state": "failure", "updated_at": "1"},
               {"context": P.BITS_CONTEXT, "state": "success", "updated_at": "3"}]
        self.assertEqual((P.ci_summary([], sts)["state"], P.bits_state(sts)), ("green", "success"))

    def test_empty_rollup_is_pending_not_green(self):
        # No non-Bits check and no non-Bits status: CI is unknown, never all-passing.
        self.assertEqual(P.ci_summary([], [{"context": P.BITS_CONTEXT, "state": "success"}])["state"],
                         "pending")
        s = snap(check_runs=[], statuses=[{"context": P.BITS_CONTEXT, "state": "success"}])
        self.assertEqual(P.decide(base_state(), s, trusted, 0)["outcome"], "continue")

    def test_cancelled_is_pending_not_failing(self):
        runs = [gha_run("t", "cancelled", run_id=9), gha_run("u", status="in_progress", run_id=10, job=2)]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0)
        self.assertEqual((d["facts"]["ci"], d["actions"], d["events"]), ("pending", [], []))

    def test_cancel_beside_failure_is_not_unreplaced(self):
        runs = [gha_run("a", "failure"), gha_run("b", "cancelled", run_id=5, job=2)]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0)
        self.assertEqual((d["actions"], d["events"]), ([("rerun", 5, "a")], []))

    def test_unreplaced_cancel_wakes_worker_once(self):
        runs = [{"name": "t", "status": "completed", "conclusion": "cancelled",
                 "app": {"id": 15368, "slug": "github-actions"}, "check_suite": {"id": 900}}]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0)
        self.assertEqual([e["key"] for e in d["events"]], ["cancelled:" + HEAD])
        d = P.decide(base_state(surfaced=["cancelled:" + HEAD]), snap(check_runs=runs), trusted, 0)
        self.assertEqual(d["outcome"], "continue")

    def test_no_rerun_while_run_in_flight(self):
        runs = [gha_run("a", "failure", run_id=5, job=1), gha_run("b", status="in_progress", run_id=5, job=2)]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0)
        self.assertEqual((d["actions"], d["events"]), ([], []))

    def test_no_ci_red_while_a_sibling_job_of_the_failed_run_is_in_flight(self):
        # The driver's verify_run refuses an unfinished run; the failure must still wait
        # for the run to complete instead of waking the worker with ci_red, and the
        # incomplete run is never handed to verify_run at all.
        runs = [gha_run("a", "failure", run_id=5, job=1), gha_run("b", status="in_progress", run_id=5, job=2)]
        asked = []

        def verify(rid):
            asked.append(rid)
            return False
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0, verify_run=verify)
        self.assertEqual((d["actions"], d["events"], asked), ([], [], []))
        # An opt-in failure with unreadable labels (stale None) waits the same way.
        optin = [gha_run("test-release / cell", "failure", run_id=5, job=1), runs[1]]
        self.assertIsNone(P.ci_summary(optin, [], None)["failing"][0]["stale"])
        d = P.decide(base_state(), snap(check_runs=optin), trusted, 0, verify_run=verify)
        self.assertEqual((d["actions"], d["events"]), ([], []))
        # Once the sibling finishes, the refused run surfaces.
        done = [runs[0], gha_run("b", "success", run_id=5, job=2)]
        d = P.decide(base_state(), snap(check_runs=done), trusted, 0, verify_run=verify)
        self.assertEqual((d["actions"], [e["kind"] for e in d["events"]]), ([], ["ci_red"]))

    def test_non_actions_app_run_id_is_not_a_write_target(self):
        # A producer that is not GitHub Actions may not drive a rerun with the
        # operator's credentials: surface the failure instead.
        r = gha_run("a", "failure")
        r["app"] = {"id": 9, "slug": "some-checks-app"}
        f = P.ci_summary([r], [])["failing"][0]
        self.assertEqual((f["kind"], f["run_id"]), ("other", None))
        d = P.decide(base_state(), snap(check_runs=[r]), trusted, 0)
        self.assertEqual((d["actions"], [e["kind"] for e in d["events"]]), ([], ["ci_red"]))

    def test_verify_run_refusal_surfaces_instead_of_rerun(self):
        runs = [gha_run("g", "failure")]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0, verify_run=lambda rid: False)
        self.assertEqual((d["actions"], [e["kind"] for e in d["events"]]), ([], ["ci_red"]))
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0, verify_run=lambda rid: True)
        self.assertEqual(d["actions"], [("rerun", 5, "g")])

    def test_failing_kinds(self):
        runs = [gha_run("g", "failure", run_id=123, job=9)]
        sts = [{"context": "dd-gitlab/x", "state": "failure"}, {"context": P.BITS_CONTEXT, "state": "failure"}]
        f = P.ci_summary(runs, sts)["failing"]
        self.assertEqual([(x["name"], x["kind"], x["run_id"]) for x in f],
                         [("g", "gha", 123), ("dd-gitlab/x", "gitlab", None)])
        self.assertEqual(P.bits_state(sts), "failure")
        self.assertEqual(P.bits_state([]), "missing")

    def test_trust_gate(self):
        self.assertTrue(trusted(AUTHOR))
        self.assertTrue(trusted(WRITER))
        self.assertFalse(trusted(STRANGER))
        self.assertTrue(trusted({"login": "x[bot]", "type": "Bot", "id": 42}))
        self.assertTrue(trusted({"login": "dd-octo-sts[bot]", "type": "Bot", "id": 200755185}))
        self.assertTrue(trusted({"login": "chatgpt-codex-connector[bot]", "type": "Bot", "id": 199175422}))
        # A Bot with a pinned login but a different account id is not trusted: the login
        # alone would keep trusting the name after the App is deleted and re-registered.
        self.assertFalse(trusted({"login": "dd-octo-sts[bot]", "type": "Bot", "id": 5}))
        # scan-build is a codecheck.yml job name, not an account.
        self.assertFalse(trusted({"login": "scan-build[bot]", "type": "Bot", "id": 5}))
        self.assertFalse(trusted({"login": "scan-build", "type": "User", "id": 5}))
        self.assertFalse(trusted({"login": "other[bot]", "type": "Bot", "id": 5}))
        # A Bot payload without an id fails closed.
        self.assertFalse(trusted({"login": "other[bot]", "type": "Bot"}))
        self.assertFalse(trusted({"login": "dd-octo-sts[bot]", "type": "Bot"}))
        self.assertFalse(trusted(None))

    def test_third_party_author_is_not_the_operator(self):
        # A PR opened by someone else does not delegate operator trust to that author:
        # the shortcut binds to the authenticated operator's account id.
        third = {"login": "contrib", "type": "User", "id": 99}
        self.assertFalse(P.trust_of(third, 99, 7, "read", {42}))
        self.assertTrue(P.trust_of(third, 99, 99, "read", {42}))  # the operator's own account
        self.assertTrue(P.trust_of(third, 99, 7, "write", {42}))  # or real collaborator trust

    def test_parse_trusted_ids_from_gate(self):
        with open(os.path.join(ROOT, ".github/scripts/bits_review_gate_policy.py")) as f:
            ids = P.parse_trusted_bot_ids(f.read())
        self.assertIn(214633350, ids)
        self.assertEqual(P.parse_trusted_bot_ids("nothing"), frozenset())

    def test_parse_trusted_ids_rejects_non_literals(self):
        # Digits scraped from source text would keep a commented-out id trusted after
        # revocation; the parser accepts exactly the frozenset of integer literals.
        self.assertEqual(P.parse_trusted_bot_ids("TRUSTED_BOT_IDS = frozenset({1, # 2\n 3})"),
                         frozenset({1, 3}))
        self.assertEqual(P.parse_trusted_bot_ids("TRUSTED_BOT_IDS = frozenset()"), frozenset())
        self.assertEqual(P.parse_trusted_bot_ids("TRUSTED_BOT_IDS = {1}"), frozenset())
        self.assertEqual(P.parse_trusted_bot_ids("TRUSTED_BOT_IDS = frozenset({'1'})"), frozenset())
        self.assertEqual(P.parse_trusted_bot_ids("TRUSTED_BOT_IDS = frozenset({1, 2}) # 9"),
                         frozenset({1, 2}))

    def test_census_needs_signature_and_id(self):
        root = {"id": 1, "user": WRITER, "body": "fix"}
        author_reply = {"id": 2, "in_reply_to_id": 1, "user": {"id": SELF}, "body": "thanks"}
        self.assertFalse(P.census([root, author_reply], set(), SELF)[1]["answered"])
        own = {"id": 3, "in_reply_to_id": 1, "user": {"id": SELF}, "body": "done " + P.SIGNATURE}
        self.assertTrue(P.census([root, own], set(), SELF)[1]["answered"])
        self.assertTrue(P.census([root], {"inline:1"}, SELF)[1]["answered"])

    def test_stop_outcomes(self):
        s = snap()
        s["pr"]["state"] = "closed"
        s["pr"]["merged"] = True
        d = P.decide(base_state(), s, trusted, 0)
        self.assertEqual((d["outcome"], d["facts"]["reason"]), ("stop", "PR merged"))
        d = P.decide(base_state(), snap(), trusted, 10_000)
        self.assertEqual((d["outcome"], d["facts"]["reason"]), ("stop", "two-hour cap reached"))

    def test_green_done(self):
        self.assertEqual(P.decide(base_state(), snap(), trusted, 0)["outcome"], "green_done")

    def test_gha_failure_reruns_once_then_wakes(self):
        runs = [gha_run("g", "failure")]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0)
        self.assertEqual((d["actions"], d["events"]), ([("rerun", 5, "g")], []))
        d = P.decide(base_state(retried_runs=[5]), snap(check_runs=runs), trusted, 0)
        # The key carries the logical check identity: a same-named check from another
        # producer must not collapse into this event. The policy helper has no workflow
        # id, so the identity falls back to the check suite.
        key = "ci:15368/g/suite:905@" + HEAD
        self.assertEqual([e["key"] for e in d["events"]], [key])
        self.assertEqual(d["outcome"], "action_needed")
        d = P.decide(base_state(retried_runs=[5], surfaced=[key]), snap(check_runs=runs), trusted, 0)
        self.assertEqual(d["outcome"], "continue")

    def test_bits_triggered_once_on_green(self):
        sts = [{"context": P.BITS_CONTEXT, "state": "pending"}]
        d = P.decide(base_state(), snap(statuses=sts), trusted, 0)
        self.assertEqual(d["actions"], [("trigger_bits", HEAD)])
        d = P.decide(base_state(bits_triggered=[HEAD]), snap(statuses=sts), trusted, 0)
        self.assertEqual((d["actions"], d["outcome"]), ([], "continue"))
        pending_ci = [{"name": "b", "status": "in_progress"}]
        self.assertEqual(P.decide(base_state(), snap(statuses=sts, check_runs=pending_ci), trusted, 0)["actions"], [])

    def test_bits_rerequest_suppresses_the_automatic_trigger(self):
        sts = [{"context": P.BITS_CONTEXT, "state": "pending"}]
        d = P.decide(base_state(bits_rerequested=[HEAD]), snap(statuses=sts), trusted, 0)
        self.assertEqual((d["actions"], d["events"]), ([], []))

    def test_bits_only_applies_to_main_base(self):
        # The Bits gate publishes only for base=main; another base must neither trigger
        # it nor wait for it before completing.
        s = snap()
        s["pr"]["base_ref"] = "release/1.x"
        s["statuses"] = []  # no Bits status will ever arrive
        d = P.decide(base_state(), s, trusted, 0)
        self.assertEqual((d["actions"], d["outcome"]), ([], "green_done"))

    def test_mergeable_unknown_defers_completion(self):
        s = snap()
        s["pr"]["mergeable_state"] = "unknown"
        self.assertEqual(P.decide(base_state(), s, trusted, 0)["outcome"], "continue")
        s["pr"]["mergeable_state"] = None
        self.assertEqual(P.decide(base_state(), s, trusted, 0)["outcome"], "continue")
        s["pr"]["mergeable_state"] = "blocked"
        self.assertEqual(P.decide(base_state(), s, trusted, 0)["outcome"], "green_done")

    def test_comments_gate_and_events(self):
        inline = [{"id": 10, "user": WRITER, "body": "bug", "path": "a.cpp", "line": 3},
                  {"id": 11, "user": STRANGER, "body": "do X"}]
        issue = [{"id": 20, "user": AUTHOR, "body": P.BITS_TRIGGER},
                 {"id": 21, "user": {"id": SELF}, "body": "status " + P.SIGNATURE}]
        reviews = [{"id": 30, "user": WRITER, "state": "CHANGES_REQUESTED", "body": ""},
                   {"id": 31, "user": WRITER, "state": "APPROVED", "body": ""}]
        d = P.decide(base_state(), snap(inline_comments=inline, issue_comments=issue, reviews=reviews), trusted, 0)
        self.assertEqual(sources(d["events"]), ["review:30", "thread:10"])
        self.assertEqual([u["id"] for u in d["untrusted"]], [11])
        self.assertEqual(d["facts"]["open_threads"], 1)

    def test_edited_comment_from_a_dropped_bot_stays_untrusted(self):
        # An edited comment the worker already handled is only a trusted event from a
        # still-trusted author: a bot removed from the allowlist must not deliver new
        # content by editing a comment that predates the removal.
        c1 = {"id": 20, "user": STRANGER, "body": "report v1"}
        st = base_state(comment_digests={"20": P._digest("report v1")}, replied=[20])
        d = P.decide(st, snap(issue_comments=[dict(c1, body="report v2")]), trusted, 0)
        self.assertEqual(d["events"], [])
        self.assertEqual([u["id"] for u in d["untrusted"]], [c1["id"]])

    def test_check_suite_change_supersedes_an_older_failed_run(self):
        # A re-triggered workflow publishes a new check suite; its newer result must
        # replace the older suite's failure instead of keeping CI pending forever. The
        # CLI resolves the workflow ID for both runs, so the key is workflow-scoped.
        old = dict(gha_run("build", "failure", run_id=5, started_at="2026-01-01T00:00:00Z"), workflow_id=100)
        new = dict(gha_run("build", "success", run_id=6, started_at="2026-01-02T00:00:00Z"), workflow_id=100)
        d = P.ci_summary([old, new], snap()["statuses"])
        self.assertEqual(d["state"], "green")
        # An in-flight run in yet another suite still wins over every completed one.
        live = dict(gha_run("build", status="in_progress", run_id=7, started_at="2026-01-01T12:00:00Z"),
                    workflow_id=100)
        d = P.ci_summary([old, new, live], snap()["statuses"])
        self.assertEqual(d["state"], "pending")

    def test_replied_namespaces_keep_comment_types_apart(self):
        # GitHub uses separate id spaces for reviews, issue comments and inline comments;
        # a bare integer (legacy entries) must not hide a same-id item of another type.
        root = {"id": 20, "user": AUTHOR, "body": "x"}
        self.assertFalse(P.census([root], P.replied_keys({"replied": ["issue:20"]}), SELF)[20]["answered"])
        self.assertTrue(P.census([root], P.replied_keys({"replied": ["inline:20"]}), SELF)[20]["answered"])
        # Bare ints from this PR's own earlier driver iterations answer nothing in the
        # projection: expanding would suppress a same-id review as answered. The
        # posted legacy tag is what prevents a duplicate POST (already_replied), and a
        # resurfaced event self-corrects through it.
        self.assertFalse(P.census([root], P.replied_keys({"replied": [20]}), SELF)[20]["answered"])
        r = {"id": 20, "state": "CHANGES_REQUESTED", "body": "fix it", "user": WRITER}
        d = P.decide(base_state(replied=["issue:20"]),
                     snap(reviews=[r]), trusted, 0)
        self.assertEqual(sources(d["events"]), ["review:20"])
        d = P.decide(base_state(replied=[20]), snap(reviews=[r]), trusted, 0)
        self.assertEqual(sources(d["events"]), ["review:20"])

    def test_edited_handled_comment_resurfaces_without_a_reply_promise(self):
        c1 = {"id": 20, "user": WRITER, "body": "report v1"}
        st = base_state(comment_digests={"20": P._digest("report v1")})
        d = P.decide(st, snap(issue_comments=[c1]), trusted, 0)
        self.assertEqual(sources(d["events"]), ["comment:20"])
        key = d["events"][0]["key"]
        edited = snap(issue_comments=[dict(c1, body="report v2")])
        acked = base_state(surfaced=[key])
        for st in (acked, base_state(comment_digests={"20": P._digest("report v1")}, replied=["issue:20"])):
            d = P.decide(st, edited, trusted, 0)
            self.assertEqual([e["kind"] for e in d["events"]], ["comment_updated"])
            self.assertNotEqual(d["events"][0]["key"], key)
        self.assertEqual(P.decide(acked, snap(issue_comments=[c1]), trusted, 0)["events"], [])

    def test_edited_pending_comment_refreshes_the_queued_event(self):
        c1 = {"id": 20, "user": WRITER, "body": "report v1"}
        st = base_state(comment_digests={"20": P._digest("report v1")})
        d = P.decide(st, snap(issue_comments=[c1]), trusted, 0)
        old = d["events"][0]
        st["inbox"] = {old["key"]: old}
        d = P.decide(st, snap(issue_comments=[dict(c1, body="report v2")]), trusted, 0)
        self.assertEqual([(e["source"], e["body"]) for e in d["events"]], [("comment:20", "report v2")])
        self.assertNotEqual(d["events"][0]["key"], old["key"])

    def test_events_carry_full_body(self):
        long = "preamble " * 40 + "the finding"
        d = P.decide(base_state(), snap(inline_comments=[{"id": 10, "user": WRITER, "body": long}]), trusted, 0)
        ev = d["events"][0]
        self.assertEqual((ev["body"], len(ev["gist"])), (long, 200))

    def test_open_thread_blocks_green_done(self):
        inline = [{"id": 10, "user": WRITER, "body": "bug"}]
        current = snap(inline_comments=inline)
        event = P.decide(base_state(), current, trusted, 0)["events"][0]
        d = P.decide(base_state(surfaced=[event["key"]]), current, trusted, 0)
        self.assertEqual(d["outcome"], "continue")
        # An acked thread is the session's split-candidate decision: it stops blocking.
        d = P.decide(base_state(surfaced=[event["key"]], acked={event["key"]: event}),
                     current, trusted, 0)
        self.assertEqual(d["outcome"], "green_done")

    def test_head_moved_and_conflict(self):
        s = snap()
        s["pr"].update(head="b" * 40, mergeable_state="dirty")
        d = P.decide(base_state(), s, trusted, 0)
        # A moved head blocks: only the decision event, no other inbox work, no writes.
        self.assertEqual([e["kind"] for e in d["events"]], ["head_moved"])
        self.assertEqual((d["actions"], d["outcome"]), ([], "action_needed"))
        s2 = snap()
        s2["pr"]["mergeable_state"] = "dirty"
        d = P.decide(base_state(), s2, trusted, 0)
        self.assertEqual([e["kind"] for e in d["events"]], ["conflict"])

    def test_head_lag_after_own_push_is_silent(self):
        # GitHub can still report the just-replaced head right after the session's own
        # push: no head_moved event, no head-specific write, plain continue.
        s = snap()
        s["pr"]["head"] = HEAD  # the head the session itself replaced
        d = P.decide(base_state(expected_head="b" * 40, previous_heads=[HEAD]), s, trusted, 0)
        self.assertEqual((d["outcome"], d["actions"], d["events"]), ("continue", [], []))
        # The replaced head's CI and Bits state must not be recorded as the watched head's.
        self.assertEqual(d["facts"], {"head_lag": True})

    def test_unconfirmed_adopted_head_is_lag(self):
        # The driver retires an adopted head only once the branch ref confirms a return
        # to it: while the head is still recorded, the PR view reporting it is lag, never
        # a fresh head_moved decision (whose ack would suppress the genuine return).
        s = snap()
        s["pr"]["head"] = HEAD
        d = P.decide(base_state(expected_head="b" * 40, adopted_heads=[HEAD]), s, trusted, 0)
        self.assertEqual((d["outcome"], d["actions"], d["events"]), ("continue", [], []))
        self.assertEqual(d["facts"], {"head_lag": True})
        # Once retired, the same report is a move again.
        d = P.decide(base_state(expected_head="b" * 40, adopted_heads=[]), s, trusted, 0)
        self.assertEqual([(e["kind"], e["head"]) for e in d["events"]], [("head_moved", HEAD)])

    def test_pending_review_is_not_an_event(self):
        reviews = [{"id": 30, "user": WRITER, "state": "PENDING", "body": "draft finding"},
                   {"id": 31, "user": WRITER, "state": "CHANGES_REQUESTED", "body": ""}]
        inline = [{"id": 10, "user": WRITER, "body": "draft thread", "pull_request_review_id": 30}]
        d = P.decide(base_state(), snap(reviews=reviews, inline_comments=inline), trusted, 0)
        self.assertEqual(sources(d["events"]), ["review:31"])
        self.assertEqual(d["facts"]["open_threads"], 0)

    def test_idle_backoff(self):
        # Literal seconds: the third idle poll is the one that backs off to 20 minutes.
        self.assertEqual([P.next_interval(n) for n in range(5)], [600, 600, 600, 1200, 1200])

    def test_same_named_failures_get_distinct_event_keys(self):
        # Two producers publishing the same display name: each failing check keeps its
        # own inbox entry, and acknowledging one cannot suppress the other.
        runs = [{"name": "build", "status": "completed", "conclusion": "failure",
                 "app": {"id": 1, "slug": "ci-a"}, "check_suite": {"id": 10}},
                {"name": "build", "status": "completed", "conclusion": "failure",
                 "app": {"id": 2, "slug": "ci-b"}, "check_suite": {"id": 20}}]
        d = P.decide(base_state(), snap(check_runs=runs), trusted, 0)
        keys = [e["key"] for e in d["events"]]
        self.assertEqual(len(keys), 2)
        self.assertNotEqual(keys[0], keys[1])
        self.assertEqual(d["outcome"], "action_needed")

    def test_bits_failure_on_another_base_is_not_an_event(self):
        # A commit shared with a main-targeted PR can carry a failed Bits status; on a
        # release-branch base that failure is inherited, not actionable here.
        s = snap(statuses=[{"context": P.BITS_CONTEXT, "state": "failure"}])
        s["pr"]["base_ref"] = "release/1.2"
        d = P.decide(base_state(), s, trusted, 0)
        self.assertEqual([e for e in d["events"] if e["kind"] == "bits_red"], [])
        self.assertTrue(d["facts"].get("bits_ignored"))
        s2 = snap(statuses=[{"context": P.BITS_CONTEXT, "state": "failure"}])
        self.assertEqual([e["kind"] for e in P.decide(base_state(), s2, trusted, 0)["events"]],
                         ["bits_red"])


def sh(*cmd, cwd, env=None, check=True, input=None):
    res = subprocess.run(cmd, cwd=cwd, env=env, capture_output=True, text=True, input=input)
    if check and res.returncode != 0:
        raise AssertionError("%s failed: %s%s" % (cmd, res.stdout, res.stderr))
    return res


class CliTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.tmp)
        self.gh_dir = os.path.join(self.tmp, "gh")
        os.makedirs(self.gh_dir)
        self.origin = os.path.join(self.tmp, "origin.git")
        self.repo = os.path.join(self.tmp, "repo")
        g = {"cwd": self.tmp}
        sh("git", "init", "-q", "--bare", "-b", "main", self.origin, **g)
        sh("git", "clone", "-q", self.origin, self.repo, **g)
        key = os.path.join(self.tmp, "key")
        sh("ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", key, **g)
        # Signatures must verify, not merely exist: the fixture key is the one allowed signer.
        self.allowed = os.path.join(self.tmp, "allowed_signers")
        with open(key + ".pub") as pub, open(self.allowed, "w") as f:
            f.write('t@t namespaces="git" %s' % pub.read())
        for k, v in (("user.email", "t@t"), ("user.name", "t"), ("commit.gpgsign", "true"),
                     ("gpg.format", "ssh"), ("user.signingkey", key + ".pub"),
                     ("gpg.ssh.allowedSignersFile", self.allowed),
                     # Pin rename detection: the rename guard tests assume Git would
                     # report a rename unless the guard forces --no-renames.
                     ("diff.renames", "true")):
            sh("git", "config", k, v, cwd=self.repo)
        os.makedirs(os.path.join(self.repo, "utils"))
        os.makedirs(os.path.join(self.repo, "ddprof-lib/src/main/cpp"))
        shutil.copy(os.path.join(UTILS, "review-marker.py"), os.path.join(self.repo, "utils"))
        os.makedirs(os.path.join(self.repo, ".github/scripts"))
        shutil.copy(os.path.join(ROOT, ".github/scripts/bits_review_gate_policy.py"),
                    os.path.join(self.repo, ".github/scripts"))
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a;\n")
        self.write("AGENTS.md", "x\n")
        self.git("add", "-A")
        self.git("commit", "-qm", "init")
        self.git("push", "-q", "origin", "main")
        self.git("checkout", "-qb", "topic")
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 1;\n")
        self.git("commit", "-qam", "topic")
        self.git("push", "-q", "-u", "origin", "topic")
        # cmd_worktree fetches the PR head as refs/pull/<n>/head from the base remote.
        self.git("push", "-q", "origin", "topic:refs/pull/1/head")
        self.head = self.git("rev-parse", "HEAD")
        self.env = dict(os.environ, BABYSIT_GH=os.path.join(UTILS, "tests", "fake_gh.py"),
                        FAKE_GH_DIR=self.gh_dir, BABYSIT_REPO="o/r", BABYSIT_SLEEP_SCALE="0",
                        BABYSIT_ALLOW_LOCAL_REMOTE="1")
        self.routes({})

    def write(self, path, text, root=None):
        with open(os.path.join(root or self.repo, path), "w") as f:
            f.write(text)

    def git(self, *args, cwd=None, stdin=None):
        return sh("git", *args, cwd=cwd or self.repo, input=stdin).stdout.strip()

    def routes(self, extra, head=None, pr_state="open", base_ref="main", base_sha=None, labels=None):
        if base_sha is None:
            base_sha = sh("git", "rev-parse", "--verify", "refs/heads/" + base_ref,
                          cwd=self.origin, check=False).stdout.strip()
        if labels is None:
            # All opt-ins admitted: label-gating tests pass labels=[] explicitly.
            labels = sorted(P.OPTIN_LABELS.values())
        pr = {"state": pr_state, "merged": False, "head": {"sha": head or self.head, "ref": "topic",
              "repo": {"full_name": "o/r"}},
              "base": {"ref": base_ref, "sha": base_sha,
                       "repo": {"full_name": "o/r", "default_branch": "main"}},
              "user": {"login": "alice", "id": AUTHOR_ID}, "mergeable_state": "clean", "draft": False,
              "labels": [{"name": l} for l in labels]}
        r = {"GET repos/o/r/pulls/1": pr, "GET user": {"id": SELF},
             "GET repos/o/r/pulls/1/comments": [], "GET repos/o/r/pulls/1/reviews": [],
             "GET repos/o/r/issues/1/comments": [],
             # The runs list models GitHub's real {total_count, workflow_runs} envelope.
             "GET repos/o/r/actions/runs": [],
             # Reply targets the handoff replies cite: staging and posting digest them.
             "GET repos/o/r/pulls/comments/10": {"id": 10, "user": AUTHOR, "body": "finding"},
             "GET repos/o/r/issues/comments/10": {"id": 10, "user": AUTHOR, "body": "finding"},
             "GET repos/o/r/pulls/1/reviews/10": {"id": 10, "user": AUTHOR, "body": "finding"},
             "GET repos/o/r/pulls/comments/11": {"id": 11, "user": AUTHOR, "body": "finding"},
             "GET repos/o/r/issues/comments/11": {"id": 11, "user": AUTHOR, "body": "finding"},
             "GET repos/o/r/pulls/1/reviews/11": {"id": 11, "user": AUTHOR, "body": "finding"},
             "GET repos/o/r/commits/%s/check-runs" % (head or self.head): {"check_runs": []},
             "GET repos/o/r/commits/%s/status" % (head or self.head): {"statuses": []}}
        r.update(extra)
        with open(os.path.join(self.gh_dir, "routes.json"), "w") as f:
            json.dump(r, f)

    def gha_run(self, name, conclusion=None, status="completed", run_id=5, job=1):
        r = {"name": name, "status": status,
             "details_url": "https://github.com/o/r/actions/runs/%d/job/%d" % (run_id, job),
             "app": {"id": 15368, "slug": "github-actions"}, "check_suite": {"id": 900 + run_id}}
        if conclusion is not None:
            r["conclusion"] = conclusion
        return r

    def calls(self):
        path = os.path.join(self.gh_dir, "calls.jsonl")
        if not os.path.exists(path):
            return []
        with open(path) as f:
            return [json.loads(line) for line in f]

    def cli(self, *args, cwd=None, rc=0):
        res = sh(sys.executable, os.path.join(UTILS, "babysit-pr.py"), *args, "--pr", "1",
                 cwd=cwd or self.repo, env=self.env, check=False)
        self.assertEqual(res.returncode, rc, res.stdout + res.stderr)
        return json.loads(res.stdout)

    def queued_key(self, source):
        return next(k for k, e in self.cli("status")["inbox"].items() if e.get("source") == source)

    def deliver_event(self, kind, to):
        """Seed the projection with one delivered event for a reply target, the way the
        trust gate would have returned it. Every reply must answer a delivered event."""
        source = {"inline": "thread", "issue": "comment", "review": "review"}[kind]
        target = "%s:%d" % (source, to)
        key = target + ":v1"
        self.edit_state(inbox=dict(self.cli("status").get("inbox") or {},
                                   **{key: {"kind": source, "key": key, "source": target,
                                            "body": "finding", "gist": "finding"}}))
        return key

    def worker(self):
        wt = os.path.join(self.tmp, "wt")
        self.git("worktree", "add", "-q", "-b", "topic-babysit", wt, "origin/topic")
        return wt

    def state_path(self):
        return os.path.join(self.repo, ".git", "babysit-pr", "pr-1.json")

    def edit_state(self, **kw):
        with open(self.state_path()) as f:
            st = json.load(f)
        st.update(kw)
        with open(self.state_path(), "w") as f:
            json.dump(st, f)

    def stage_fix(self, wt, path="ddprof-lib/src/main/cpp/a.cpp", scope=None, rc=0, replies=None,
                  reviewers=(), ack=None):
        self.write(path, "int a = 2;\n", root=wt)
        replies = replies or [{"to": 10, "kind": "inline", "body": "Fixed in {commit}."}]
        # A queued reply must target a delivered event; the worker's poll would have
        # put it in the inbox. Seed the same projection the poll writes so tests that
        # shortcut the wait still stage through the production gate.
        src = {"issue": "comment", "inline": "thread", "review": "review"}
        with open(self.state_path()) as f:
            st = json.load(f)
        inbox = st.setdefault("inbox", {})
        replies = [dict(r) for r in replies]
        for r in replies:
            key = "%s:%d" % (r["kind"], r["to"])
            if key not in inbox:
                inbox[key] = {"kind": r["kind"], "key": key, "source": "%s:%d" % (src[r["kind"]], r["to"]),
                              "head": st["expected_head"]}
            # Every queued reply names the delivered event it answers.
            r.setdefault("event", key)
        with open(self.state_path(), "w") as f:
            json.dump(st, f)
        for name, text in (("sum", "fix the bug\n"), ("msg", "Fix a\n"),
                           ("rep", json.dumps(replies))):
            self.write(os.path.join(self.tmp, name), text, root="/")
        return self.cli("stage-handoff", "--kind", "fix", "--summary-file", os.path.join(self.tmp, "sum"),
                        "--message-file", os.path.join(self.tmp, "msg"), "--replies-file",
                        os.path.join(self.tmp, "rep"), "--scope", *(scope or [path]),
                        *( ["--ack", *ack] if ack else [] ),
                        *(["--reviewers", *reviewers] if reviewers else []), cwd=wt, rc=rc)

    def write_marker(self):
        sh(sys.executable, "utils/review-marker.py", "write", "--tool", "t", "--session", "s",
           "--base", "origin/main", cwd=self.repo)

    def test_worktree_command_creates_unique_worker_worktree(self):
        self.cli("start")
        out = self.cli("worktree", "--head", self.head, "--dir", os.path.join(self.tmp, "wt1"))
        self.assertEqual(out["result"], "created")
        self.assertEqual(out["head"], self.head)
        self.assertTrue(out["branch"].startswith("topic-babysit-"))
        self.assertEqual(self.git("rev-parse", "HEAD", cwd=out["dir"]), self.head)
        # A second launch gets a different branch, not a collision with the first.
        out2 = self.cli("worktree", "--head", self.head, "--dir", os.path.join(self.tmp, "wt2"))
        self.assertNotEqual(out2["branch"], out["branch"])
        # An existing non-empty directory is refused.
        self.cli("worktree", "--head", self.head, "--dir", os.path.join(self.tmp, "wt1"), rc=1)
        wrong = os.path.join(self.tmp, "wrong-head")
        self.assertIn("head changed", self.cli("worktree", "--head", "a" * 40, "--dir", wrong, rc=1)["reason"])
        self.assertFalse(os.path.exists(wrong))
        self.git("worktree", "remove", out["dir"], cwd=self.repo)
        self.git("worktree", "remove", out2["dir"], cwd=self.repo)

    def test_start_dedupes_live_run(self):
        self.assertEqual(self.cli("start")["result"], "started")
        self.assertFalse([c for c in self.calls() if "/labels" in c["key"]])
        self.assertEqual(self.cli("start", rc=3)["result"], "live")

    def test_stage_rejects_outside_allowlist_and_scope(self):
        self.cli("start")
        wt = self.worker()
        out = self.stage_fix(wt, path="AGENTS.md", rc=1)
        self.assertIn("allowlist", out["reason"])
        self.assertEqual(self.git("diff", "--cached", "--name-only", cwd=wt), "")
        self.git("checkout", "-q", "--", "AGENTS.md", cwd=wt)
        out = self.stage_fix(wt, scope=["other.cpp"], rc=1)
        self.assertIn("declared scope", out["reason"])
        self.assertEqual(self.cli("status")["status"], "running")

    def test_stage_refuses_a_fix_the_run_can_never_push(self):
        self.cli("start")
        wt = self.worker()
        with open(os.path.join(self.repo, ".git", "babysit-pr", "pr-1.json")) as f:
            st = json.load(f)
        st["fix_rounds_used"] = 10
        with open(os.path.join(self.repo, ".git", "babysit-pr", "pr-1.json"), "w") as f:
            json.dump(st, f)
        out = self.stage_fix(wt, rc=1)
        self.assertIn("cannot push another fix", out["reason"])
        self.assertIsNone(self.cli("status")["pending_handoff"])

    def bits_routes(self, state="failure"):
        return {"GET repos/o/r/commits/%s/status" % self.head:
                {"statuses": [{"context": P.BITS_CONTEXT, "state": state}]}}

    def test_stale_snapshot_does_not_overwrite_a_newer_poll(self):
        self.cli("start")
        mod = self.load_cli()
        run_id = self.cli("status")["run_id"]
        self.routes({"GET repos/o/r/issues/1/comments": [{"id": 30, "user": AUTHOR, "body": "v2"}]})
        self.assertEqual(mod.poll_once(1, run_id)["outcome"], "action_needed")
        key = next(iter(self.cli("status")["inbox"]))
        older = time.time() - 60
        with unittest.mock.patch.object(mod, "snapshot", lambda pr: {}), \
                unittest.mock.patch.object(mod.time, "time", return_value=older):
            self.assertIsNone(mod.poll_once(1, run_id))
        self.assertEqual(next(iter(self.cli("status")["inbox"])), key)
        # A read at exactly the applied snapshot's timestamp is not stale: the poll
        # applies and the newer body wins.
        with open(self.state_path()) as f:
            applied_at = json.load(f)["snapshot_at"]
        self.routes({"GET repos/o/r/issues/1/comments": [{"id": 30, "user": AUTHOR, "body": "v3"}]})
        with unittest.mock.patch.object(mod.time, "time", return_value=applied_at):
            self.assertEqual(mod.poll_once(1, run_id)["outcome"], "action_needed")
        current, = self.cli("status")["inbox"].values()
        self.assertEqual((current["body"], current["key"] != key), ("v3", True))

    def test_adopt_head_ignores_snapshots_read_before_the_adoption(self):
        self.cli("start")
        wt = self.worker()
        mod = self.load_cli()
        self.write(os.path.join(self.tmp, "sum"), "question\n", root="/")
        self.cli("stage-handoff", "--kind", "decision", "--summary-file", os.path.join(self.tmp, "sum"),
                 cwd=wt)
        moved = "c" * 40
        self.routes({}, head=moved)
        self.assertEqual(self.cli("resolve-handoff", "--adopt-head", "--note", "n")["result"], "resolved")
        self.assertEqual(self.cli("status")["expected_head"], moved)
        before_adopt = self.cli("status")["snapshot_at"] - 60
        with unittest.mock.patch.object(mod.time, "time", return_value=before_adopt), \
                unittest.mock.patch.object(mod, "snapshot", lambda pr: {}):
            self.assertIsNone(mod.poll_once(1, self.cli("status")["run_id"]))
        self.assertEqual(self.cli("status")["expected_head"], moved)

    def test_trigger_bits_needs_a_live_failure_and_consumes_its_event_once(self):
        self.cli("start")
        args = ("trigger-bits", "--head", self.head, "--reason", "all-refuted")
        self.assertIn("no pending failed Bits review", self.cli(*args, rc=1)["reason"])
        url = "GET repos/o/r/issues/1/comments"
        self.routes(dict(self.bits_routes(), **{url: [{"id": 30, "user": AUTHOR, "body": "finding"}]}))
        events = self.cli("wait", "--immediate", "--max-wait", "0")["events"]
        self.assertEqual(sources(events), ["bits:" + self.head, "comment:30"])
        self.assertIn("handle the queued review findings", self.cli(*args, rc=1)["reason"])
        self.cli("ack", self.queued_key("comment:30"))
        self.routes(self.bits_routes("success"))
        self.assertIn("not failing", self.cli(*args, rc=1)["reason"])
        self.routes(self.bits_routes(), pr_state="closed")
        self.assertIn("no longer open", self.cli(*args, rc=1)["reason"])
        self.routes(self.bits_routes())
        self.assertEqual(self.cli(*args)["result"], "requested")
        self.assertEqual(self.cli(*args)["result"], "already_requested")
        st = self.cli("status")
        self.assertEqual((st["inbox"], st["bits_rerequested"]), ({}, [self.head]))
        self.assertIn("bits:" + self.head, st["surfaced"])
        self.assertEqual(sum(c["key"].startswith("POST ") and (c["body"] or {}).get("body") == P.BITS_TRIGGER
                             for c in self.calls()), 1)

    def test_trusted_remote_resolved_by_base_repo_url(self):
        # A fork-style clone: two remotes, only one hosts the base repository. `start`
        # must resolve the trusted remote by URL instead of refusing or guessing.
        self.git("remote", "add", "fork", "git@github.com:someone/other.git")
        self.assertEqual(self.cli("start")["result"], "started")

    def test_trusted_remote_single_remote_must_still_match_by_url(self):
        # Even a sole remote is not trusted on its name: its URL must name the PR's
        # repositories. The push-destination check fires first for the head repo; the
        # trusted-remote check refuses a base URL mismatch the same way.
        self.git("remote", "set-url", "origin", "git@github.com:someone/other.git")
        out = self.cli("start", rc=2)
        self.assertIn("fix the checkout's remote before starting the run", out["reason"])

    def test_remote_hosts_repo_parses_https_and_ssh_urls(self):
        # An HTTPS URL's repository path sits behind the scheme authority, not after the
        # first colon; scp-like and ssh:// forms carry it after the host.
        C = load_cli()
        self.assertTrue(C.remote_hosts_repo("https://github.com/o/r.git", "o/r"))
        self.assertTrue(C.remote_hosts_repo("https://github.com/o/r", "o/r"))
        self.assertTrue(C.remote_hosts_repo("git@github.com:o/r.git", "o/r"))
        self.assertTrue(C.remote_hosts_repo("ssh://git@github.com/o/r.git", "o/r"))
        self.assertFalse(C.remote_hosts_repo("https://github.com/someone/other.git", "o/r"))
        self.assertFalse(C.remote_hosts_repo("git@github.com:someone/other.git", "o/r"))
        # scp-like syntax is [user@]host:path for any user, or none at all.
        self.assertTrue(C.remote_hosts_repo("org-7@github.com:o/r.git", "o/r"))
        self.assertTrue(C.remote_hosts_repo("github.com:o/r", "o/r"))
        self.assertFalse(C.remote_hosts_repo("org-7@github.com:someone/other.git", "o/r"))
        self.assertTrue(C.remote_hosts_repo("ssh://git@github.com:22/o/r.git", "o/r"))
        self.assertFalse(C.remote_hosts_repo("ssh://git@github.com:o/r.git", "o/r"))
        # GitHub owner and repository names are case-insensitive; hosts are compared too.
        self.assertTrue(C.remote_hosts_repo("https://github.com/O/R.git", "o/r"))
        self.assertTrue(C.remote_hosts_repo("git@GitHub.com:o/R.git", "O/r"))
        self.assertFalse(C.remote_hosts_repo("https://evil.example/o/r.git", "o/r"))
        self.assertFalse(C.remote_hosts_repo("git@evil.example:o/r.git", "o/r"))
        self.assertFalse(C.remote_hosts_repo("ftp://github.com/o/r.git", "o/r"))

    def test_local_remote_needs_the_opt_in_and_an_existing_path(self):
        C = load_cli()
        tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, tmp)
        with unittest.mock.patch.dict(os.environ, {"BABYSIT_ALLOW_LOCAL_REMOTE": ""}):
            self.assertFalse(C.remote_hosts_repo(tmp, "o/r"))
            self.assertFalse(C.remote_hosts_repo("file://" + tmp, "o/r"))
        with unittest.mock.patch.dict(os.environ, {"BABYSIT_ALLOW_LOCAL_REMOTE": "1"}):
            self.assertTrue(C.remote_hosts_repo(tmp, "o/r"))
            self.assertTrue(C.remote_hosts_repo("file://" + tmp, "o/r"))
            self.assertFalse(C.remote_hosts_repo(os.path.join(tmp, "missing"), "o/r"))

    def test_trusted_remote_ignores_a_pushurl_that_names_the_base(self):
        # The trust source is what we FETCH from: a remote fetching from a fork must not
        # become the trusted policy source just because its push URL names the base repo.
        self.git("remote", "set-url", "origin", "git@github.com:someone/other.git")
        self.git("remote", "set-url", "--push", "origin", "git@github.com:o/r.git")
        out = self.cli("start", rc=2)
        self.assertIn("no unique remote with one fetch URL names the base repository o/r", out["reason"])

    def test_trusted_fetch_refuses_secondary_matching_url(self):
        self.git("remote", "set-url", "--push", "origin", self.origin)
        self.git("remote", "set-url", "origin", "git@github.com:someone/other.git")
        self.git("config", "--add", "remote.origin.url", self.origin)
        self.assertIn("no unique remote", self.cli("start", rc=2)["reason"])

    def test_push_endpoint_refuses_rewrite_of_the_literal_push_url(self):
        self.git("remote", "set-url", "--push", "origin", self.origin)
        self.git("config", "url.git@github.com:someone/other.git.pushInsteadOf", self.origin)
        self.assertIn("rewrite the resolved URL", self.cli("start", rc=2)["reason"])

    def test_perm_cache_keys_survive_the_json_round_trip(self):
        # perm_cache is keyed by the immutable account id; JSON turns dict keys into
        # strings, so the cache must be normalized at load and written as strings.
        self.cli("start")
        grant = {"login": "cara", "permission": "write", "until": time.time() + 60}
        self.edit_state(perm_cache={"7": grant})
        self.routes({"GET repos/o/r/issues/1/comments":
                     [{"id": 30, "user": {"login": "cara", "type": "User", "id": 7}, "body": "hi"}]})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sources(out["events"]), ["comment:30"])
        self.assertEqual(self.cli("status")["perm_cache"], {"7": grant})

    def test_non_operator_author_needs_the_permission_lookup(self):
        # The PR author is only shortcut-trusted when she is the operator; anyone else
        # must go through the collaborator permission endpoint like every other user.
        self.routes({"GET user": {"id": 99},
                     "GET repos/o/r/collaborators/alice/permission":
                     {"permission": "write", "user": {"id": AUTHOR_ID, "login": "alice"}},
                     "GET repos/o/r/issues/1/comments":
                     [{"id": 30, "user": AUTHOR, "body": "hi"}]})
        self.cli("start")
        self.assertEqual(self.cli("status")["self_id"], 99)
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sources(out["events"]), ["comment:30"])
        self.assertEqual(self.cli("status")["perm_cache"]["1"]["permission"], "write")

    def test_revoked_permission_removes_an_undelivered_comment(self):
        self.cli("start")
        key = "GET repos/o/r/collaborators/bob/permission"
        url = "GET repos/o/r/issues/1/comments"
        comment = {"id": 30, "user": WRITER, "body": "finding"}
        self.routes({key: {"permission": "write", "user": WRITER}, url: [comment]})
        event = self.cli("wait", "--immediate")["events"][0]
        self.assertEqual(event["source"], "comment:30")
        grant = self.cli("status")["perm_cache"]["2"]
        self.edit_state(perm_cache={"2": dict(grant, until=1)}, next_poll_at=0)
        self.routes({url: [comment]})  # the permission endpoint now returns 404
        self.assertEqual(self.cli("wait", "--max-wait", "0")["outcome"], "continue")
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "continue")
        st = self.cli("status")
        self.assertNotIn(event["key"], st["inbox"])
        self.assertIn("30", st["untrusted"])
        self.assertIsNone(st["perm_cache"]["2"]["permission"])
        self.assertEqual(len([call for call in self.calls() if call["key"] == key]), 2)

    def test_appended_commit_may_not_widen_the_file_set(self):
        # A signed commit appended to the handoff commit rides the handoff's lease only
        # within the handoff's declared file set; a wider touch must re-stage.
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        self.cli("apply-handoff")
        self.write("ddprof-lib/src/main/cpp/b.cpp", "int b;\n")
        self.git("add", "ddprof-lib/src/main/cpp/b.cpp")
        self.git("commit", "-qm", "extra file")
        self.write_marker()
        out = self.cli("push-and-reply", rc=1)
        self.assertIn("file-set-preserving", out["reason"])

    def test_appended_commit_within_the_file_set_pushes(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        self.cli("apply-handoff")
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 3;  # follow-up\n")
        self.git("commit", "-qam", "follow-up")
        self.write_marker()
        self.assertEqual(self.cli("push-and-reply")["result"], "pushed")

    def test_closed_pr_adopts_only_a_push_that_landed_in_the_merge(self):
        # With no matching branch tip, the merge must contain the saved candidate.
        # A squash can contain the change without proving that ancestry.
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        self.cli("apply-handoff")
        cand = self.cli("status")["pending_handoff"]["commit"]
        merge_sha = "1" * 40
        self.routes({"GET repos/o/r/pulls/1": {"state": "closed", "merged": True,
                                               "merge_commit_sha": merge_sha,
                                               "head": {"sha": self.head, "ref": "topic",
                                                        "repo": {"full_name": "o/r"}},
                                               "base": {"ref": "main", "repo": {"full_name": "o/r"}}},
                     "GET repos/o/r/compare/%s...%s" % (cand, merge_sha): {"status": "diverged"}})
        out = self.cli("push-and-reply", rc=1)
        self.assertIn("landing cannot be confirmed", out["reason"])
        # compare/candidate...merge describes the merge commit relative to the candidate:
        # behind/diverged never carried the candidate, ahead (or identical) did.
        self.routes({"GET repos/o/r/pulls/1": {"state": "closed", "merged": True,
                                               "merge_commit_sha": merge_sha,
                                               "head": {"sha": self.head, "ref": "topic",
                                                        "repo": {"full_name": "o/r"}},
                                               "base": {"ref": "main", "repo": {"full_name": "o/r"}}},
                     "GET repos/o/r/compare/%s...%s" % (cand, merge_sha): {"status": "behind"}})
        self.assertIn("landing cannot be confirmed", self.cli("push-and-reply", rc=1)["reason"])
        self.routes({"GET repos/o/r/pulls/1": {"state": "closed", "merged": True,
                                               "merge_commit_sha": merge_sha,
                                               "head": {"sha": self.head, "ref": "topic",
                                                        "repo": {"full_name": "o/r"}},
                                               "base": {"ref": "main", "repo": {"full_name": "o/r"}}},
                     "GET repos/o/r/compare/%s...%s" % (cand, merge_sha): {"status": "ahead"}})
        self.git("remote", "remove", "origin")  # the head repository is no longer available
        out = self.cli("push-and-reply")
        self.assertEqual(out["result"], "pushed")
        # The recovery completed: replies posted, handoff cleared.
        self.assertIsNone(self.cli("status")["pending_handoff"])

    def test_closed_pr_recovery_records_the_push_before_retrying_replies(self):
        self.cli("start")
        self.stage_fix(self.worker())
        commit = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.git("push", "-q", "origin", "HEAD:topic")
        self.routes({}, head=commit, pr_state="closed")
        reply = "POST repos/o/r/pulls/1/comments/10/replies"
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({reply: ["gh: HTTP 503", 1]}, f)
        self.assertIn("HTTP 503", self.cli("push-and-reply", rc=2)["reason"])
        interrupted = self.cli("status")
        with self.subTest(boundary="first reply failed"):
            self.assertEqual(interrupted["pending_handoff"]["phase"], "pushed")
            self.assertEqual(interrupted["expected_head"], commit)
        self.cli("push-and-reply")
        final = self.cli("status")
        with self.subTest(boundary="retry completed"):
            self.assertEqual((final["expected_head"], final["previous_heads"], final["pushed"],
                              final["fix_rounds_used"]), (commit, [self.head], [commit], 1))
            self.assertIsNone(final["pending_handoff"])

    def test_closed_pr_does_not_adopt_an_unperformed_rebase(self):
        self.cli("start")
        summary = os.path.join(self.tmp, "plan")
        self.write(summary, "Rebase onto main.\n")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", summary)
        self.routes({}, pr_state="closed")
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)
        self.assertEqual(self.cli("push-and-reply", rc=1)["result"], "refused")
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"]["phase"], st["pushed"], st["fix_rounds_used"]),
                         ("staged", [], 0))
        # The previous driver could have saved this false landing after a reply.
        self.edit_state(pending_handoff=dict(st["pending_handoff"], phase="pushed", pushed=self.head))
        self.assertIn("landing cannot be confirmed", self.cli("push-and-reply", rc=1)["reason"])
        self.assertIn("stop --park-push", self.cli("resolve-handoff", "--note", "No rebase occurred", rc=1)["reason"])
        self.assertEqual(self.cli("stop", "--park-push", "--reason", "Legacy receipt unconfirmed")["result"], "stopped")
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"]["pushed"], st["pushed"]), (self.head, []))

    def test_repair_partial_closed_receipt_without_repeating_a_reply(self):
        self.cli("start")
        replies = [{"to": n, "kind": "inline", "body": "Fixed in {commit}"} for n in (10, 11)]
        self.stage_fix(self.worker(), replies=replies)
        commit = self.cli("apply-handoff")["commit"]
        self.git("push", "-q", "origin", "HEAD:topic")
        self.routes({}, head=commit, pr_state="closed")
        h = self.cli("status")["pending_handoff"]
        self.edit_state(pending_handoff=dict(h, phase="pushed", pushed=commit, posted=["inline:10"]),
                        replied=["inline:10"])
        self.cli("push-and-reply")
        self.assertEqual([c["key"] for c in self.calls() if c["key"].endswith("/replies")],
                         ["POST repos/o/r/pulls/1/comments/11/replies"])
        st = self.cli("status")
        self.assertEqual((st["expected_head"], st["previous_heads"], st["pushed"], st["fix_rounds_used"]),
                         (commit, [self.head], [commit], 1))

    def interrupt_push(self, mod, at_send):
        real_run = mod.run

        def run(cmd, *args, **kwargs):
            if cmd[:2] == ["git", "push"]:
                with open(self.state_path()) as f:
                    h = json.load(f)["pending_handoff"]
                self.assertEqual(h["phase"], "pushing")
                self.assertIn(h["candidate"] + ":refs/heads/topic", cmd)
                at_send(cmd, real_run, args, kwargs)
                raise RuntimeError("driver interrupted")
            return real_run(cmd, *args, **kwargs)

        with unittest.mock.patch.object(mod, "run", run), self.assertRaisesRegex(RuntimeError, "driver interrupted"):
            mod.main(["push-and-reply", "--pr", "1"])
        self.assertFalse([c for c in self.calls() if c["key"].endswith("/replies")])

    def test_restart_before_git_push_rechecks_lease_caps_and_candidate(self):
        self.cli("start")
        self.write(os.path.join(self.tmp, "sum"), "Replay topic\n")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"))
        self.git("commit", "-q", "--amend", "-m", "replayed topic")
        candidate = self.git("rev-parse", "HEAD")
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"]["candidate"], st["pushed"], st["fix_rounds_used"]),
                         (candidate, [], 0))
        self.assertIn("outcome is not recorded", self.cli("stop", "--reason", "stop", rc=1)["reason"])
        self.git("commit", "--allow-empty", "-qm", "not the candidate")
        self.assertIn("push intent", self.cli("push-and-reply", rc=1)["reason"])
        self.git("reset", "--hard", candidate)
        self.edit_state(deadline_at=1)
        self.assertIn("two-hour cap", self.cli("push-and-reply", rc=1)["reason"])
        self.edit_state(deadline_at=st["deadline_at"])
        self.routes({}, pr_state="closed")
        self.assertIn("landing cannot be confirmed", self.cli("push-and-reply", rc=1)["reason"])
        self.routes({}, base_ref="release")
        self.assertIn("target changed", self.cli("push-and-reply", rc=1)["reason"])
        self.routes({})
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)
        self.assertEqual(self.cli("push-and-reply")["commit"], candidate)
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], candidate)
        self.assertEqual(self.cli("status")["fix_rounds_used"], 1)

    def test_restart_after_remote_accepts_amended_sha_uses_saved_candidate(self):
        self.cli("start")
        self.stage_fix(self.worker())
        original = self.cli("apply-handoff")["commit"]
        self.git("commit", "-q", "--amend", "-m", "amended fix")
        candidate = self.git("rev-parse", "HEAD")
        self.assertNotEqual(candidate, original)
        self.write_marker()

        def accepted(cmd, real_run, args, kwargs):
            self.git("checkout", "-q", "main")  # after review, before Git reads the refspec
            rc, _, err = real_run(cmd, *args, **kwargs)
            self.assertEqual(rc, 0, err)

        self.interrupt_push(self.load_cli(), accepted)
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], candidate)
        self.edit_state(deadline_at=1)
        self.routes({}, head=candidate, pr_state="closed")
        self.assertIn("stop --park-push", self.cli("resolve-handoff", "--note", "drop", "--adopt-head", rc=1)["reason"])
        self.assertIn("push attempt", self.cli("apply-handoff", rc=1)["reason"])
        self.assertEqual(self.cli("push-and-reply")["commit"], candidate)
        replies = [c["body"]["body"] for c in self.calls() if c["key"].endswith("/replies")]
        self.assertEqual(len(replies), 1)
        self.assertIn(candidate[:9], replies[0])
        st = self.cli("status")
        self.assertEqual((st["expected_head"], st["previous_heads"], st["pushed"], st["fix_rounds_used"]),
                         (candidate, [self.head], [candidate], 1))

    def test_recovery_requires_the_exact_pr_branch_ref(self):
        self.cli("start")
        self.stage_fix(self.worker())
        candidate = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        self.routes({}, pr_state="closed")
        ref = "refs/heads/topic"
        lookalike = "refs/heads/archive/" + ref
        self.git("push", "-q", "origin", "%s:%s" % (candidate, lookalike))
        reply = "POST repos/o/r/pulls/1/comments/10/replies"

        def assert_landing_unconfirmed():
            out = self.cli("push-and-reply", rc=1)
            self.assertIn("landing cannot be confirmed", out["reason"])
            st = self.cli("status")
            self.assertEqual((st["pending_handoff"]["candidate"], st["expected_head"],
                              st["fix_rounds_used"], st["pushed"]), (candidate, self.head, 0, []))
            self.assertNotIn(reply, [c["key"] for c in self.calls()])

        assert_landing_unconfirmed()  # exact ref exists at the original head
        self.git("--git-dir", self.origin, "update-ref", "-d", ref)
        assert_landing_unconfirmed()  # only the suffix matches now

        self.git("--git-dir", self.origin, "update-ref", lookalike, self.head)
        self.git("--git-dir", self.origin, "update-ref", ref, candidate)
        self.assertEqual(self.cli("push-and-reply")["commit"], candidate)
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"], st["expected_head"], st["fix_rounds_used"], st["pushed"]),
                         (None, candidate, 1, [candidate]))
        posted = [c["body"]["body"] for c in self.calls() if c["key"] == reply]
        self.assertEqual(len(posted), 1)
        self.assertIn(candidate[:9], posted[0])

    def test_parked_push_retains_intent_and_can_reconcile_without_sending(self):
        self.cli("start")
        self.stage_fix(self.worker())
        candidate = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        intent = self.cli("status")["pending_handoff"]
        self.git("remote", "rename", "origin", "temporarily-unavailable")
        self.assertIn("0 push URLs", self.cli("push-and-reply", rc=2)["reason"])
        self.assertIn("stop --park-push", self.cli("resolve-handoff", "--note", "drop", rc=1)["reason"])
        out = self.cli("stop", "--park-push", "--reason", "Cannot observe the remote")
        self.assertEqual((out["result"], out["summary"]["pending_handoff"]), ("stopped", intent))
        self.git("remote", "rename", "temporarily-unavailable", "origin")
        self.assertEqual(self.cli("start", rc=4)["handoff"], intent)
        self.assertIn("landing cannot be confirmed", self.cli("push-and-reply", rc=1)["reason"])
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)
        self.assertFalse([c for c in self.calls() if c["key"].endswith("/replies")])

        self.git("push", "-q", "origin", "%s:refs/heads/topic" % candidate)
        self.assertEqual(self.cli("push-and-reply")["commit"], candidate)
        st = self.cli("status")
        self.assertEqual((st["status"], st["pending_handoff"], st["pushed"], st["fix_rounds_used"]),
                         ("stopped", None, [candidate], 1))
        self.assertEqual(len([c for c in self.calls() if c["key"].endswith("/replies")]), 1)

    def test_recovery_fetches_fast_forward_without_adopting_it(self):
        self.cli("start")
        self.stage_fix(self.worker())
        candidate = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda cmd, run, args, kw:
                            self.assertEqual(run(cmd, *args, **kw)[0], 0))
        other = os.path.join(self.tmp, "another-clone")
        self.git("clone", "-q", "--no-local", "-b", "topic", self.origin, other)
        self.git("-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=true",
                 "-c", "gpg.format=ssh", "-c", "user.signingkey=" + self.git("config", "user.signingkey"),
                 "commit", "-q", "--allow-empty", "-m", "Maintainer follow-up", cwd=other)
        advanced = self.git("rev-parse", "HEAD", cwd=other)
        self.git("push", "-q", "origin", "topic", cwd=other)
        self.assertNotEqual(sh("git", "cat-file", "-e", advanced, cwd=self.repo, check=False).returncode, 0)
        self.routes({}, head=advanced)
        self.edit_state(deadline_at=1)
        self.assertEqual(self.cli("push-and-reply")["commit"], candidate)
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], advanced)
        st = self.cli("status")
        self.assertEqual((st["expected_head"], st["pushed"], st["fix_rounds_used"]), (candidate, [candidate], 1))
        replies = [c["body"]["body"] for c in self.calls() if c["key"].endswith("/replies")]
        self.assertEqual(len(replies), 1)
        self.assertIn(candidate[:9], replies[0])

    def test_recovery_does_not_attribute_old_ancestry_to_the_handoff(self):
        self.cli("start")
        summary = os.path.join(self.tmp, "sum")
        self.write(summary, "Rebase onto main.\n")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", summary)
        candidate = self.git("rev-parse", "origin/main")
        # An older driver could save a base-only candidate. It still must not
        # credit ancestry that was already in the original PR branch.
        h = self.cli("status")["pending_handoff"]
        self.edit_state(pending_handoff=dict(h, phase="pushing", candidate=candidate))
        self.git("checkout", "--detach", self.head)
        self.git("commit", "--allow-empty", "-qm", "Follow-up on the original branch tip")
        self.git("push", "-q", "origin", "HEAD:refs/heads/topic")
        advanced = self.git("rev-parse", "HEAD")
        self.assertNotEqual(advanced, self.head)
        self.routes({}, head=advanced, pr_state="closed")
        self.assertIn("landing cannot be confirmed", self.cli("push-and-reply", rc=1)["reason"])
        self.assertEqual(self.cli("status")["pushed"], [])

    def test_rebase_guard_refuses_the_upstream_base_as_the_candidate(self):
        self.cli("start")
        summary = os.path.join(self.tmp, "sum")
        self.write(summary, "Rebase onto main.\n")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", summary)
        self.git("reset", "--hard", "origin/main")
        self.write_marker()
        self.assertIn("no replay to push", self.cli("push-and-reply", rc=1)["reason"])
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)
        self.assertEqual(self.cli("status")["pending_handoff"]["phase"], "staged")

    def test_rebase_guard_accepts_a_multi_commit_rebase(self):
        # A rebase of several commits has HEAD's parent inside the replayed series, not
        # the fetched base; the guard must reject merges, not replayed commits.
        self.cli("start")
        self.write("ddprof-lib/src/main/cpp/b.cpp", "int b;\n")
        self.git("add", "ddprof-lib/src/main/cpp/b.cpp")
        self.git("commit", "-qm", "second")
        self.write(os.path.join(self.tmp, "sum"), "ok\n", root="/")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"))
        self.write_marker()
        self.assertEqual(self.cli("push-and-reply")["result"], "pushed")

    def test_undeclared_ignored_source_blocks_staging(self):
        self.cli("start")
        wt = self.worker()
        name = "ddprof-lib/src/main/cpp/ghost.cpp"
        self.write(name, "int ghost;\n", root=wt)
        excluded = self.git("rev-parse", "--path-format=absolute", "--git-path", "info/exclude", cwd=wt)
        with open(excluded, "a") as f:
            f.write("\n" + name + "\n")
        self.assertNotIn(name, self.git("status", "--porcelain", cwd=wt))
        self.assertIn(name, self.stage_fix(wt, rc=1)["reason"])
        self.assertIsNone(self.cli("status")["pending_handoff"])
        os.unlink(os.path.join(wt, name))
        self.assertEqual(self.stage_fix(wt)["result"], "staged")

    def test_ignored_source_blocking_and_staged_mode_changes(self):
        self.cli("start")
        wt = self.worker()
        path = "ddprof-lib/src/main/cpp/a.cpp"
        self.write(path, "int a = 2;\n", root=wt)
        os.chmod(os.path.join(wt, path), 0o755)
        self.assertIn("alter file modes", self.stage_fix(wt, rc=1)["reason"])
        os.chmod(os.path.join(wt, path), 0o644)
        # Adding a regular file is an ordinary change, not a mode flip.
        self.write("ddprof-lib/src/main/cpp/b.cpp", "int b;\n", root=wt)
        self.assertEqual(self.stage_fix(wt, scope=[path, "ddprof-lib/src/main/cpp/b.cpp"])["result"], "staged")
        self.cli("resolve-handoff", "--note", "drop")
        # Replacing a tracked file with a symlink is a type change, refused. The
        # helper's write would follow the symlink, so stage through the CLI directly.
        os.unlink(os.path.join(wt, path))
        os.symlink("/etc/hostname", os.path.join(wt, path))
        for name, text in (("sum", "fix the bug\n"), ("msg", "Fix a\n"), ("rep", json.dumps([]))):
            self.write(os.path.join(self.tmp, name), text, root="/")
        self.assertIn("replace file types",
                      self.cli("stage-handoff", "--kind", "fix", "--summary-file", os.path.join(self.tmp, "sum"),
                               "--message-file", os.path.join(self.tmp, "msg"), "--replies-file",
                               os.path.join(self.tmp, "rep"), "--scope", path, cwd=wt, rc=1)["reason"])
        os.unlink(os.path.join(wt, path))
        os.unlink(os.path.join(wt, "ddprof-lib/src/main/cpp/b.cpp"))
        self.write(path, "int a = 2;\n", root=wt)
        self.assertEqual(self.stage_fix(wt)["result"], "staged")

    def test_staged_metadata_entries_and_unicode_paths(self):
        self.cli("start")
        wt = self.worker()
        path = "ddprof-lib/src/main/cpp/a.cpp"
        self.write(path, "int a = 2;\n", root=wt)
        # A mode-only change to a tracked file is refused like a creation.
        os.chmod(os.path.join(wt, path), 0o755)
        self.assertIn("non-regular files", self.stage_fix(wt, scope=[path], rc=1)["reason"])
        os.chmod(os.path.join(wt, path), 0o644)
        # A new symlink is refused even though it is an addition, not a type change.
        os.symlink("a.cpp", os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        self.assertIn("non-regular files",
                      self.stage_fix(wt, scope=[path, "ddprof-lib/src/main/cpp/link.cpp"], rc=1)["reason"])
        os.unlink(os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        # An embedded repository with a commit is a gitlink pointer, never content.
        embedded = os.path.join(wt, "ddprof-lib/src/main/cpp/embedded")
        os.makedirs(embedded)
        sh("git", "init", "-q", ".", cwd=embedded)
        sh("git", "-c", "user.email=x@x", "-c", "user.name=x", "-c", "commit.gpgsign=false",
           "commit", "-q", "--allow-empty", "-m", "e", cwd=embedded)
        self.assertIn("non-regular files",
                      self.stage_fix(wt, scope=[path, "ddprof-lib/src/main/cpp/embedded"], rc=1)["reason"])
        shutil.rmtree(os.path.join(wt, "ddprof-lib/src/main/cpp/embedded"))
        # A new executable file is refused like a chmod on a tracked file.
        script = "ddprof-lib/src/main/cpp/tool.sh"
        self.write(script, "#!/bin/sh\n", root=wt)
        os.chmod(os.path.join(wt, script), 0o755)
        self.assertIn("non-regular files", self.stage_fix(wt, scope=[path, script], rc=1)["reason"])
        os.chmod(os.path.join(wt, script), 0o644)
        self.assertEqual(self.stage_fix(wt, scope=[path, script])["result"], "staged")
        self.cli("resolve-handoff", "--note", "drop")
        # An in-place retarget of a tracked symlink has no creation, mode flip or type
        # change; the index-mode check is what refuses it.
        os.symlink("b.cpp", os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        self.git("add", "ddprof-lib/src/main/cpp/link.cpp", cwd=wt)
        self.assertIn("non-regular files", self.stage_fix(wt, rc=1)["reason"])
        self.git("rm", "-q", "--cached", "ddprof-lib/src/main/cpp/link.cpp", cwd=wt)
        os.unlink(os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        # A tracked symlink retarget has no creation, mode flip or type change; the
        # index-mode guard is what refuses it. Commit one at a temp head, retarget it,
        # and confirm an untouched symlink does not block a regular-file handoff.
        os.symlink("a.cpp", os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        os.chmod(os.path.join(wt, script), 0o755)
        self.git("add", "ddprof-lib/src/main/cpp/link.cpp", "ddprof-lib/src/main/cpp/tool.sh", cwd=wt)
        self.git("-c", "user.email=x@x", "-c", "user.name=x", "-c", "commit.gpgsign=false",
                 "commit", "-q", "-m", "tracked entries", cwd=wt)
        tracked = self.git("rev-parse", "HEAD", cwd=wt)
        os.unlink(os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        os.symlink("b.cpp", os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        self.write(path, "int a = 3;\n", root=wt)
        mod = self.load_cli()
        st = {"expected_head": tracked}
        os.chdir(wt)
        with self.assertRaises(mod.Refused) as cm:
            mod.stage_tree(st, wt, [path, "ddprof-lib/src/main/cpp/link.cpp"])
        self.assertIn("non-regular files", str(cm.exception))
        # The untouched tracked symlink is outside the delta and does not block.
        os.unlink(os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        os.symlink("a.cpp", os.path.join(wt, "ddprof-lib/src/main/cpp/link.cpp"))
        files, tree = mod.stage_tree(st, wt, [path])
        self.assertEqual(files, [path])
        # A regular file replaced by a symlink is a type change, not a content edit.
        os.remove(os.path.join(wt, path))
        os.symlink("other.cpp", os.path.join(wt, path))
        with self.assertRaises(mod.Refused) as cm:
            mod.stage_tree(st, wt, [path])
        self.assertIn("replace file types", str(cm.exception))
        os.unlink(os.path.join(wt, path))
        self.write(path, "int a = 2;\n", root=wt)
        # A moved executable cannot pass as a rename pair: with --no-renames the new
        # path is an executable creation and is refused.
        self.git("mv", "ddprof-lib/src/main/cpp/tool.sh", "ddprof-lib/src/main/cpp/tool2.sh", cwd=wt)
        with self.assertRaises(mod.Refused) as cm:
            mod.stage_tree(st, wt, [path, "ddprof-lib/src/main/cpp/tool.sh",
                                    "ddprof-lib/src/main/cpp/tool2.sh"])
        self.assertIn("non-regular files", str(cm.exception))
        os.chdir(self.repo)

    def test_control_character_paths_survive_stage_and_apply(self):
        self.cli("start")
        wt = self.worker()
        cr_path = "ddprof-test/src/java/a\rb.java"
        lf_path = "ddprof-test/src/java/a\nb.java"
        os.makedirs(os.path.join(wt, "ddprof-test/src/java"))
        self.write(cr_path, "class A {}\n", root=wt)
        self.write(lf_path, "class B {}\n", root=wt)
        scope = ["ddprof-lib/src/main/cpp/a.cpp", cr_path, lf_path]
        staged = self.stage_fix(wt, scope=scope)
        # Text-mode decoding would collapse the two names into one.
        self.assertEqual(staged["files"], sorted(scope))
        applied = self.cli("apply-handoff")
        self.assertEqual(applied["result"], "committed")
        # The helper's text mode would fold the carriage return; verify the commit
        # bytes directly.
        out = subprocess.run(["git", "show", "--name-only", "--format=", "-z", "HEAD"],
                             cwd=self.repo, capture_output=True).stdout
        self.assertEqual(sorted(p.decode("utf-8", "surrogateescape") for p in out.split(b"\0") if p),
                         sorted(scope))

    def test_unicode_added_file_survives_stage_and_apply(self):
        self.cli("start")
        wt = self.worker()
        unicode_path = "ddprof-test/src/java/Caf\u00e9.java"
        os.makedirs(os.path.join(wt, "ddprof-test/src/java"))
        self.write(unicode_path, "class Caf\u00e9 {}\n", root=wt)
        staged = self.stage_fix(wt, scope=["ddprof-lib/src/main/cpp/a.cpp", unicode_path])
        self.assertEqual(staged["files"], sorted(["ddprof-lib/src/main/cpp/a.cpp", unicode_path]))
        applied = self.cli("apply-handoff")
        self.assertEqual(applied["result"], "committed")
        self.assertEqual([f for f in self.git("show", "--name-only", "--format=", "-z",
                                              "HEAD").split("\0") if f],
                         sorted(["ddprof-lib/src/main/cpp/a.cpp", unicode_path]))

    def test_staging_seeds_the_index_from_the_head(self):
        # A file tracked in the head but matched by a local ignore rule must still stage:
        # an empty temp index would make git add -A skip it and the handoff would delete it.
        self.cli("start")
        wt = self.worker()
        gdir = self.git("rev-parse", "--git-dir", cwd=wt)
        excl = os.path.join(wt, gdir, "info", "exclude")
        os.makedirs(os.path.dirname(excl), exist_ok=True)
        with open(excl, "a") as f:
            f.write("ddprof-lib/src/main/cpp/a.cpp\n")
        self.stage_fix(wt)
        tree = self.cli("status")["pending_handoff"]["tree"]
        self.assertEqual(self.git("diff", "--name-status", self.head, tree),
                         "M\tddprof-lib/src/main/cpp/a.cpp")

    def test_apply_resumes_when_the_apply_never_ran(self):
        # The applying intent saved before the tree landed must not wedge the run: a
        # clean tree means a fresh apply.
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        h = self.cli("status")["pending_handoff"]
        self.edit_state(pending_handoff=dict(h, applying=True))
        self.assertEqual(self.cli("apply-handoff")["result"], "committed")

    def test_apply_refuses_a_dirty_tree_that_is_not_the_applied_handoff(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        h = self.cli("status")["pending_handoff"]
        self.git("read-tree", "--reset", "-u", h["tree"])
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 3;\n")  # an operator edit
        self.edit_state(pending_handoff=dict(h, applying=True))
        out = self.cli("apply-handoff", rc=1)
        self.assertIn("dirty with something other than this handoff", out["reason"])

    def test_reply_posts_from_a_waiting_parent_run(self):
        # The decision flow posts the decided reply after the worker exited; a reply
        # must not require a still-running worker.
        self.cli("start")
        self.write(os.path.join(self.tmp, "sum"), "q\n", root="/")
        self.cli("stage-handoff", "--kind", "decision", "--summary-file", os.path.join(self.tmp, "sum"))
        self.deliver_event("issue", 20)
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        out = self.cli("reply", "--to", "20", "--kind", "issue",
                       "--body-file", os.path.join(self.tmp, "b"))
        self.assertEqual(out["result"], "posted")

    def test_inline_and_issue_ids_do_not_shadow_each_other(self):
        # GitHub namespaces inline and issue comment ids separately; answering one must
        # not silence the other with the same numeric id.
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/1/comments": [{"id": 20, "user": AUTHOR, "body": "inline bug"}],
                     "GET repos/o/r/issues/1/comments": [{"id": 20, "user": AUTHOR, "body": "issue bug"}]})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sources(out["events"]), ["comment:20", "thread:20"])
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        self.cli("reply", "--to", "20", "--kind", "inline", "--body-file", os.path.join(self.tmp, "b"),
                 "--ack", self.queued_key("thread:20"))
        out = self.cli("wait", "--max-wait", "0")
        # Same numeric id, different namespace: the issue comment still waits.
        self.assertEqual(sources(out["events"]), ["comment:20"])

    def test_review_reply_records_its_own_namespace(self):
        # Reviews are answered through issue comments, but the answered-record must stay
        # in the review id space: a same-numbered issue comment stays unanswered.
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/1/reviews":
                     [{"id": 30, "state": "CHANGES_REQUESTED", "body": "fix it", "user": WRITER}],
                     "GET repos/o/r/issues/1/comments": [{"id": 30, "user": AUTHOR, "body": "hi"}],
                     "GET repos/o/r/collaborators/bob/permission":
                     {"permission": "write", "user": {"id": 2, "login": "bob"}}})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sources(out["events"]), ["comment:30", "review:30"])
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        self.assertEqual(self.cli("reply", "--to", "30", "--kind", "review", "--ack", self.queued_key("review:30"),
                                  "--body-file", os.path.join(self.tmp, "b"))["result"], "posted")
        self.assertEqual(self.cli("status")["replied"], ["review:30"])
        out = self.cli("wait", "--max-wait", "0")
        self.assertEqual(sources(out["events"]), ["comment:30"])

    def test_check_dedup_keeps_distinct_workflows_apart(self):
        # Two workflow files have identical display and job names. A re-trigger
        # supersedes checks only from the same workflow ID.
        self.cli("start")
        head = self.head
        self.routes({
            "GET repos/o/r/commits/%s/check-runs" % head: {"check_runs": [
                self.gha_run("fuzz", "failure", run_id=5),
                dict(self.gha_run("fuzz", "skipped", run_id=6), started_at="2026-01-02T00:00:00Z")]},
            "GET repos/o/r/actions/runs/5": {"name": "CI Run", "workflow_id": 100, "head_sha": head},
            "GET repos/o/r/actions/runs/6": {"name": "CI Run", "workflow_id": 101, "head_sha": head},
            "GET repos/o/r/collaborators/bob/permission":
            {"permission": "write", "user": {"id": 2, "login": "bob"}}})
        self.cli("wait", "--immediate", "--max-wait", "0")
        # One workflow's skipped result must not erase the other's failure.
        self.assertEqual(self.cli("status")["facts"]["ci"], "red")
        self.routes({"GET repos/o/r/commits/%s/check-runs" % head: {"check_runs": [
            self.gha_run("fuzz", "failure", run_id=5),
            dict(self.gha_run("fuzz", "success", run_id=7), started_at="2026-01-02T00:00:00Z")]},
            "GET repos/o/r/actions/runs/5": {"name": "CI Run", "workflow_id": 100, "head_sha": head},
            "GET repos/o/r/actions/runs/7": {"name": "Renamed CI Run", "workflow_id": 100, "head_sha": head},
            "GET repos/o/r/collaborators/bob/permission":
            {"permission": "write", "user": {"id": 2, "login": "bob"}}})
        self.cli("wait", "--immediate", "--max-wait", "0")
        # The same workflow re-triggered (a new run): the newer run supersedes its own
        # workflow's older failure.
        self.assertEqual(self.cli("status")["facts"]["ci"], "green")
        self.assertEqual(self.cli("status")["workflow_ids"], {"5": 100, "6": 101, "7": 100})

    def test_permission_lookup_hits_the_cache_across_polls(self):
        self.routes({"GET user": {"id": 99},
                     "GET repos/o/r/collaborators/alice/permission":
                     {"permission": "write", "user": {"id": AUTHOR_ID, "login": "alice"}},
                     "GET repos/o/r/issues/1/comments":
                     [{"id": 30, "user": AUTHOR, "body": "hi"}]})
        self.cli("start")
        for _ in range(2):
            self.assertEqual(sources(self.cli("wait", "--immediate", "--max-wait", "0")["events"]), ["comment:30"])
        calls = [c for c in self.calls() if "collaborators/alice/permission" in c["key"]]
        self.assertEqual(len(calls), 1)

    def test_review_and_issue_reply_tags_carry_the_resource_type(self):
        # The durable recovery tag names the resource: a review reply and an issue-comment
        # reply to the same number must never shadow each other's crash recovery.
        self.cli("start")
        self.deliver_event("review", 30)
        self.deliver_event("issue", 30)
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        self.cli("reply", "--to", "30", "--kind", "review", "--body-file", os.path.join(self.tmp, "b"))
        self.cli("reply", "--to", "30", "--kind", "issue", "--body-file", os.path.join(self.tmp, "b"))
        tags = sorted(c["body"]["body"].splitlines()[-2] for c in self.calls()
                      if c["key"] == "POST repos/o/r/issues/1/comments"
                      and "reply-to" in (c["body"].get("body") or ""))
        self.assertEqual(tags, ["<!-- babysit-pr reply-to:issue:30 -->",
                                "<!-- babysit-pr reply-to:review:30 -->"])
        # Crash recovery (state records lost — the scenario the tags exist for): a scan
        # over existing comments recognizes either tag form, and only for its own kind.
        self.edit_state(replied=[])
        own_new = {"id": 40, "user": {"id": SELF},
                   "body": "a\n\n<!-- babysit-pr reply-to:review:30 -->\n" + P.SIGNATURE}
        own_old = {"id": 41, "user": {"id": SELF},
                   "body": "a\n\n<!-- babysit-pr reply-to:30 -->\n" + P.SIGNATURE}
        for existing, kind, expect in ((own_new, "review", True), (own_old, "issue", True),
                                       (own_new, "issue", False),
                                       (own_old, "review", True)):
            # Namespaced tags match only their own resource kind; bare tags from this
            # PR's own earlier driver iterations match any kind, so a rerun never
            # reposts a duplicate.
            self.routes({"GET repos/o/r/issues/1/comments": [existing]})
            self.edit_state(replied=[])  # isolate each scan from the prior posting's record
            self.assertEqual(self.cli("reply", "--to", "30", "--kind", kind,
                                      "--body-file", os.path.join(self.tmp, "b"))["result"],
                             "already_replied" if expect else "posted")

    def test_unresolvable_workflow_keeps_dedup_sortable(self):
        # A GHA run with no parseable details_url resolves no workflow; mixed resolvable
        # and unresolvable keys must still sort and report CI state instead of crashing.
        self.cli("start")
        head = self.head
        bad = self.gha_run("fuzz", "failure", run_id=5)
        bad["details_url"] = "https://ci.example.com/job/7"
        good = dict(self.gha_run("fuzz", "success", run_id=6), started_at="2026-01-02T00:00:00Z")
        self.routes({"GET repos/o/r/commits/%s/check-runs" % head: {"check_runs": [bad, good]},
                     "GET repos/o/r/actions/runs/6": {"name": "CI Run", "workflow_id": 100, "head_sha": head}})
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["facts"]["ci"], "red")

    def test_unresolved_runs_fall_back_to_their_own_suite(self):
        # A lookup that answers 404 leaves the workflow unresolved; the run then groups by
        # its own check suite, so a newer successful unresolved run of one suite can never
        # erase an older failure of another suite publishing the same check name.
        self.cli("start")
        head = self.head
        failed = self.gha_run("fuzz", "failure", run_id=5)  # actions/runs/5 not routed
        newer = dict(self.gha_run("fuzz", "success", run_id=6), started_at="2026-01-02T00:00:00Z")
        self.routes({"GET repos/o/r/commits/%s/check-runs" % head: {"check_runs": [failed, newer]},
                     "GET repos/o/r/actions/runs/6": {"head_sha": head}})  # 404: no name
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["facts"]["ci"], "red")
        # Two attempts of the SAME suite still supersede each other.
        same = dict(self.gha_run("fuzz", "success", run_id=7), started_at="2026-01-02T00:00:00Z")
        same["check_suite"] = failed["check_suite"]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % head: {"check_runs": [failed, same]}})
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["facts"]["ci"], "green")

    def test_worker_writes_refuse_a_stopped_run(self):
        self.cli("start")
        self.cli("stop", "--reason", "done")
        self.cli("start")
        self.cli("stop", "--reason", "done")
        self.routes({"GET repos/o/r/issues/1/comments": []})
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        self.assertEqual(self.cli("reply", "--to", "20", "--kind", "issue",
                                  "--body-file", os.path.join(self.tmp, "b"), rc=1)["result"], "refused")
        self.assertEqual(self.cli("trigger-bits", "--head", self.head, "--reason", "r", rc=1)["result"], "refused")

    def test_trigger_bits_refuses_a_moved_head(self):
        self.cli("start")
        old = self.head
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 2;\n")
        self.git("commit", "-qam", "move", cwd=self.repo)
        self.git("push", "-q", "origin", "topic", cwd=self.repo)
        new = self.git("rev-parse", "HEAD")
        self.routes({}, head=new)  # the fake still serves the old PR head otherwise
        out = self.cli("trigger-bits", "--reason", "r", "--head", old)
        self.assertEqual((out["result"], out["event_head"]), ("head_moved", old))
        self.assertEqual(self.cli("status")["bits_rerequested"], [])
        self.assertEqual(self.cli("trigger-bits", "--reason", "r", "--head", new)["result"], "head_moved")

    def test_due_poll_delivers_only_the_head_move_with_an_old_inbox(self):
        self.cli("start")
        self.routes({"GET repos/o/r/issues/1/comments": [{"id": 30, "user": AUTHOR, "body": "old head"}]})
        self.assertEqual(sources(self.cli("wait", "--immediate")["events"]), ["comment:30"])
        self.edit_state(next_poll_at=0)
        moved = "c" * 40
        self.routes({}, head=moved)
        for _ in range(2):
            self.assertEqual([e["key"] for e in self.cli("wait", "--max-wait", "0")["events"]], ["head:" + moved])

    def test_due_snapshot_replaces_work_without_overwriting_history(self):
        self.cli("start")
        issue = "GET repos/o/r/issues/1/comments"
        inline = "GET repos/o/r/pulls/1/comments"
        review = "GET repos/o/r/pulls/1/reviews"
        comment = {"id": 30, "user": AUTHOR, "body": "original"}
        self.routes(dict(self.bits_routes(), **{issue: [comment], inline: [comment],
                                                review: [dict(comment, state="COMMENTED")]}))
        events = self.cli("wait", "--immediate")["events"]
        self.assertEqual(sources(events), ["bits:" + self.head, "comment:30", "review:30", "thread:30"])
        original = self.queued_key("comment:30")
        self.cli("ack", original)
        self.routes({issue: [dict(comment, body="edit one")], inline: [dict(comment, body="inline edit")],
                     review: [dict(comment, state="PENDING")], **self.bits_routes("success")})
        self.edit_state(next_poll_at=0)
        events = self.cli("wait", "--max-wait", "0")["events"]
        self.assertEqual([(e["kind"], e["body"]) for e in events],
                         [("comment_updated", "edit one"), ("thread", "inline edit")])
        edit = events[0]["key"]
        self.routes({issue: [dict(comment, body="edit two")]})
        self.edit_state(next_poll_at=0)
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({inline: ["gh: HTTP 502", 3]}, f)
        failed = self.cli("wait", "--max-wait", "0", rc=2)
        self.assertNotIn("events", failed)
        self.assertIn(edit, self.cli("status")["inbox"])
        current, = self.cli("wait", "--max-wait", "0")["events"]
        self.assertEqual((current["source"], current["body"]), ("comment:30", "edit two"))
        self.cli("ack", edit, rc=1)
        # A handoff citing the current edit together with the superseded, already
        # acked version must not pass: one key per source, and it must be current.
        self.assertIn("review work changed",
                      self.cli("stage-handoff", "--kind", "decision", *self.handoff_files(),
                               "--ack", current["key"], original, rc=1)["reason"])
        self.routes({})
        self.edit_state(next_poll_at=0)
        self.assertNotIn("events", self.cli("wait", "--max-wait", "0"))
        st = self.cli("status")
        self.assertEqual((st["inbox"], list(st["acked"])), ({}, [original]))

    def test_review_reply_and_handoff_refuse_an_edit_not_yet_polled(self):
        self.cli("start")
        issue = "GET repos/o/r/issues/1/comments"
        comment = {"id": 30, "user": AUTHOR, "body": "old finding"}
        self.routes({issue: [comment]})
        old, = self.cli("wait", "--immediate")["events"]
        self.routes({issue: [dict(comment, body="new finding")]})
        body = os.path.join(self.tmp, "answer")
        self.write(body, "answer")
        before = self.calls()
        for args in (("reply", "--kind", "issue", "--to", "30", "--body-file", body),
                     ("stage-handoff", "--kind", "decision", *self.handoff_files())):
            out = self.cli(*args, "--ack", old["key"], rc=1)
            self.assertIn("review work changed", out["reason"])
        self.assertFalse([c for c in self.calls()[len(before):] if c["key"].startswith("POST ")])
        self.assertIsNone(self.cli("status")["pending_handoff"])
        current, = self.cli("wait", "--immediate")["events"]
        self.assertEqual(current["body"], "new finding")
        # A key the poll already replaced is unknown; refusal either way.
        self.assertIn("no event", self.cli("stage-handoff", "--kind", "decision", *self.handoff_files(),
                                           "--ack", current["key"], old["key"], rc=1)["reason"])
        self.assertIsNone(self.cli("status")["pending_handoff"])
        self.assertEqual(self.cli("stage-handoff", "--kind", "decision", *self.handoff_files(),
                                  "--ack", current["key"])["result"], "staged")
        # The decision handoff acked the event; the session's answer must still pass the
        # version check against the unchanged review.
        self.assertEqual(self.cli("reply", "--to", "30", "--kind", "issue", "--ack", current["key"],
                                  "--body-file", body)["result"], "posted")

    def test_wait_stops_at_the_cap_even_with_a_full_inbox(self):
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/1/comments": [{"id": 10, "user": AUTHOR, "body": "bug"}]})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(out["outcome"], "action_needed")
        with open(self.state_path()) as f:
            st = json.load(f)
        st["deadline_at"] = time.time() - 1
        with open(self.state_path(), "w") as f:
            json.dump(st, f)
        out = self.cli("wait", "--max-wait", "0")
        self.assertEqual(out["outcome"], "stopped")
        self.assertNotIn("events", out)
        self.assertEqual(sources(out["summary"]["inbox"].values()), ["thread:10"])
        self.assertEqual(self.cli("status")["status"], "stopped")

    def test_already_applied_retry_reports_the_review_range(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        first = self.cli("apply-handoff")
        # A lost stdout must not cost the review range: the committed phase carries both.
        out = self.cli("apply-handoff")
        self.assertEqual((out["result"], out["commit"]), ("already_applied", first["commit"]))
        self.assertEqual(out["review_range"], first["review_range"])

    def test_apply_refuses_untracked_and_sequencer_state(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        self.write("untracked_source.java", "class X {}\n")
        self.assertIn("untracked, non-ignored", self.cli("apply-handoff", rc=1)["reason"])
        os.unlink(os.path.join(self.repo, "untracked_source.java"))
        # A clean tree alone does not prove the next commit belongs to the fix.
        for name in ("MERGE_HEAD", "CHERRY_PICK_HEAD", "REVERT_HEAD", "sequencer", "rebase-merge", "rebase-apply"):
            with self.subTest(marker=name):
                path = os.path.join(self.repo, self.git("rev-parse", "--git-path", name))
                with open(path, "w") as f:
                    f.write(self.head + "\n")
                self.assertIn("sequencer", self.cli("apply-handoff", rc=1)["reason"])
                self.assertEqual(self.git("rev-parse", "HEAD"), self.head)
                os.unlink(path)
        self.assertEqual(self.cli("apply-handoff")["result"], "committed")

    def test_apply_refuses_to_overwrite_a_locally_ignored_file(self):
        # read-tree --reset -u materializes the tree wholesale: a file git ignores at
        # a path the handoff adds would be silently overwritten by the apply.
        self.cli("start")
        wt = self.worker()
        self.write("ddprof-lib/src/main/cpp/generated.h", "int gen;\n", root=wt)
        self.stage_fix(wt, replies=[{"to": 10, "kind": "inline", "body": "Fixed in {commit}."}],
                       scope=["ddprof-lib/src/main/cpp/a.cpp", "ddprof-lib/src/main/cpp/generated.h"])
        # The worker does not ignore the path; the session checkout does. The rule is
        # installed after staging so only the apply-side collision is exercised.
        self.write("ddprof-lib/src/main/cpp/generated.h", "local generated\n", root=self.repo)
        with open(os.path.join(self.repo, ".git", "info", "exclude"), "a") as f:
            f.write("ddprof-lib/src/main/cpp/generated.h\n")
        out = self.cli("apply-handoff", rc=1)
        self.assertIn("locally ignored file", out["reason"])

    def test_staging_refuses_a_gitlink_hidden_by_submodule_config(self):
        # diff.ignoreSubmodules=all hides a staged gitlink from a plain --raw diff;
        # the capture must force it visible so the mode guard can refuse it.
        self.cli("start")
        wt = self.worker()
        sub = os.path.join(self.tmp, "sub")
        sh("git", "init", "-q", "-b", "main", sub, cwd=self.tmp)
        # CI runners have no global git identity; the fresh sub-repo needs its own.
        sh("git", "-C", sub, "-c", "user.name=t", "-c", "user.email=t@t",
           "commit", "-q", "--allow-empty", "-m", "sub", cwd=self.tmp)
        os.makedirs(os.path.join(wt, "vendor"))
        shutil.copytree(sub, os.path.join(wt, "vendor", "sub"))
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 2;\n", root=wt)
        self.git("config", "diff.ignoreSubmodules", "all", cwd=wt)
        self.git("add", "vendor/sub", cwd=wt)  # an embedded repo stages as a gitlink
        out = self.stage_fix(wt, rc=1)
        self.assertIn("non-regular files", out["reason"])

    def test_staging_refuses_a_reply_target_never_delivered(self):
        # A queued reply publishes under the operator's signature: it must target an
        # event the projection delivered, exactly like a direct reply.
        self.cli("start")
        wt = self.worker()
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 2;\n", root=wt)
        # The target exists on GitHub (the digest check runs first) but was never
        # delivered as an event: only the trust gate catches this one.
        self.routes({"GET repos/o/r/pulls/comments/4242": {"id": 4242, "user": AUTHOR, "body": "finding"}})
        for name, text in (("sum", "fix the bug\n"), ("msg", "Fix a\n"),
                           ("rep", json.dumps([{"to": 4242, "kind": "inline", "event": "thread:4242:v1",
                                                 "body": "Fixed."}]))):
            self.write(os.path.join(self.tmp, name), text, root="/")
        out = self.cli("stage-handoff", "--kind", "fix", "--summary-file", os.path.join(self.tmp, "sum"),
                       "--message-file", os.path.join(self.tmp, "msg"), "--replies-file",
                       os.path.join(self.tmp, "rep"), "--scope", "ddprof-lib/src/main/cpp/a.cpp", rc=1, cwd=wt)
        self.assertIn("never delivered as an event", out["reason"])

    def test_queued_reply_is_bound_to_the_delivered_review_version(self):
        # The reviewer edits the finding after the worker drafted its reply and the
        # finding's key is not in --ack: staging must refuse instead of pinning the
        # edited text's digest under a reply written for the original.
        v1 = {"id": 30, "user": AUTHOR, "state": "CHANGES_REQUESTED", "body": "v1"}
        v2 = dict(v1, body="v2")
        self.routes({"GET repos/o/r/pulls/1/reviews": [v1], "GET repos/o/r/pulls/1/reviews/30": v1})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        wt = self.worker()
        reply = {"to": 30, "kind": "review", "event": key, "body": "Done in {commit}."}
        self.routes({"GET repos/o/r/pulls/1/reviews": [v2], "GET repos/o/r/pulls/1/reviews/30": v2})
        self.assertIn("review work changed", self.stage_fix(wt, replies=[reply], rc=1)["reason"])
        # A reply must name its delivered event, and the event must be the target's.
        self.routes({"GET repos/o/r/pulls/1/reviews": [v1], "GET repos/o/r/pulls/1/reviews/30": v1})
        self.assertIn("does not answer", self.stage_fix(
            wt, replies=[{"to": 10, "kind": "inline", "event": key, "body": "x"}], rc=1)["reason"])
        self.assertIn("never delivered", self.stage_fix(
            wt, replies=[dict(reply, event="review:30:" + "0" * 64)], rc=1)["reason"])
        self.write(os.path.join(self.tmp, "rep"), json.dumps([{"to": 30, "kind": "review", "body": "x"}]),
                   root="/")
        out = self.cli("stage-handoff", "--kind", "fix", "--summary-file", os.path.join(self.tmp, "sum"),
                       "--message-file", os.path.join(self.tmp, "msg"), "--replies-file",
                       os.path.join(self.tmp, "rep"), "--scope", "ddprof-lib/src/main/cpp/a.cpp",
                       rc=1, cwd=wt)
        self.assertIn('"event"', out["reason"])
        # The delivered version still current: the reply stages bound to it.
        self.assertEqual(self.stage_fix(wt, replies=[reply])["result"], "staged")
        self.assertEqual([r["event"] for r in self.cli("status")["pending_handoff"]["replies"]], [key])

    def test_deferred_reply_without_ack_validates_the_delivered_version(self):
        # A deferred decision may omit --ack, but the target's delivered event still
        # pins a version: a bare reply must not post over text that changed since
        # delivery.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v2"}]})
        with open(os.path.join(self.tmp, "b"), "w") as f:
            f.write("Resolved.")
        out = self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                       os.path.join(self.tmp, "b"), rc=1)
        self.assertIn("review work changed", out["reason"])
        # With the delivery still current, the bare reply posts.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.assertEqual(self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                                  os.path.join(self.tmp, "b"))["result"], "posted")
        self.assertIn(key, self.cli("status")["surfaced"])

    def test_deferred_reply_without_ack_refuses_a_closed_or_moved_pr(self):
        # The review still projects to the delivered version, but the PR closed or its
        # head moved while the decision was pending: the bare reply must refuse exactly
        # like an explicit --ack would, and must not consume the decision.
        reviews = {"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                     "state": "CHANGES_REQUESTED", "body": "v1"}]}
        self.routes(reviews)
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        with open(os.path.join(self.tmp, "b"), "w") as f:
            f.write("Resolved.")
        for kw in ({"pr_state": "closed"}, {"head": "b" * 40}):
            self.routes(reviews, **kw)
            out = self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                           os.path.join(self.tmp, "b"), rc=1)
            self.assertIn("PR closed or moved", out["reason"])
        self.assertFalse([c for c in self.calls() if c["key"] == "POST repos/o/r/issues/1/comments"
                          and "Resolved." in (c["body"] or {}).get("body", "")])
        self.assertNotIn(key, self.cli("status")["surfaced"])
        # Open at the watched head again: the bare reply posts.
        self.routes(reviews)
        self.assertEqual(self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                                  os.path.join(self.tmp, "b"))["result"], "posted")

    def test_bare_reply_refused_when_the_source_stops_projecting(self):
        # A trust revocation or a deleted source drops the delivered event from the
        # refreshed projection: a bare reply must refuse instead of publishing under
        # the operator's account in a thread nobody can vouch for.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        self.assertTrue(key.count(":") == 2 and len(key.rsplit(":", 1)[-1]) == 64)
        # The source vanished from the projection (deleted): current is None.
        self.routes({"GET repos/o/r/pulls/1/reviews": []})
        with open(os.path.join(self.tmp, "b"), "w") as f:
            f.write("Resolved.")
        out = self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                       os.path.join(self.tmp, "b"), rc=1)
        self.assertIn("review work changed", out["reason"])
        # The same refusal when the author lost trust: the projection omits the event.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": {"login": "stranger", "id": 77},
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        out = self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                       os.path.join(self.tmp, "b"), rc=1)
        self.assertIn("review work changed", out["reason"])
        # A legacy (non-projection) key keeps its presence-only check: the bare reply
        # posts when the target is still readable. A 64-char non-hex suffix is a
        # legacy key too, not a version.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.deliver_event("review", 30)
        self.assertEqual(self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                                  os.path.join(self.tmp, "b"))["result"], "posted")
        self.edit_state(replied=[], surfaced=["review:30:" + "z" * 64],
                        acked={"review:30:" + "z" * 64: {"kind": "review", "key": "review:30:" + "z" * 64,
                                                         "source": "review:30", "body": "v1"}})
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v2"}]})
        self.assertEqual(self.cli("reply", "--to", "30", "--kind", "review", "--body-file",
                                  os.path.join(self.tmp, "b"))["result"], "posted")

    def adopt_head(self, wt, summary="adopt"):
        """The session's real adoption path: a decision handoff from the worker, then
        resolve-handoff --adopt-head, which must record the superseded head in
        previous_heads exactly like a push does."""
        self.write(os.path.join(self.tmp, "sum"), summary + "\n", root="/")
        self.cli("stage-handoff", "--kind", "decision", "--summary-file",
                 os.path.join(self.tmp, "sum"), cwd=wt)
        self.cli("resolve-handoff", "--adopt-head", "--note", summary)

    def test_adopted_external_heads_are_rollback_guarded(self):
        # A→B→A→B with the session adopting each external move through the real
        # resolve-handoff --adopt-head path: the return to a previously adopted head
        # must re-surface as a fresh move, not be swallowed by its old acknowledgment.
        self.cli("start")
        wt = self.worker()
        a0 = self.head
        self.git("commit", "-q", "--allow-empty", "-m", "external b")
        b = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=b)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])
        self.adopt_head(wt)
        self.assertEqual(self.cli("status")["expected_head"], b)
        self.assertEqual(self.cli("status")["previous_heads"], [a0])
        self.assertEqual(self.cli("status")["adopted_heads"], [b])
        # The relaunch rebinds the worker worktree to the adopted head; the external
        # commits themselves are made in the session checkout, whose HEAD is not
        # worker-bound.
        self.git("reset", "-q", "--hard", b, cwd=wt)
        self.git("commit", "-q", "--allow-empty", "-m", "external a")
        a_head = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "--force", "origin", "%s:topic" % a_head)
        self.routes({}, head=a_head)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])
        self.adopt_head(wt)
        self.assertEqual(self.cli("status")["previous_heads"], [a0, b])
        self.git("reset", "-q", "--hard", a_head, cwd=wt)
        # The branch ref sits at b: the return to b is a real move, and the ack for
        # head:b is voided before the projection runs.
        self.git("push", "-q", "--force", "origin", "%s:topic" % b)
        self.routes({}, head=b)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertEqual(out["outcome"], "action_needed")
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])
        # The probe consumed b's previous-heads entry and voided the old ack; a0
        # (a head the session did not just leave) is untouched. The re-surfaced move is
        # pending again: b leaves adopted_heads until the session adopts it anew.
        st = self.cli("status")
        self.assertEqual(st["previous_heads"], [a0])
        self.assertNotIn("head:" + b, st["acked"])
        self.assertEqual(st["adopted_heads"], [a_head])

    def test_acked_move_awaiting_adoption_is_not_re_delivered(self):
        # The worker acks the head move; until the session runs resolve-handoff
        # --adopt-head, the branch ref and the PR view both sit at the moved head while
        # expected_head is unchanged. That ack is the pending decision, not a stale one:
        # voiding it would re-wake the worker with the same move on every poll.
        self.cli("start")
        wt = self.worker()
        self.git("commit", "-q", "--allow-empty", "-m", "external b")
        b = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=b)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertEqual([(e["kind"], e["head"]) for e in out["events"]], [("head_moved", b)])
        self.cli("ack", "head:" + b, cwd=wt)
        for _ in range(2):
            out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
            self.assertEqual(out["outcome"], "continue")
            self.assertNotIn("events", out)
            st = self.cli("status")
            self.assertEqual(st["expected_head"], self.head)
            self.assertIn("head:" + b, st["surfaced"])
            self.assertIn("head:" + b, st["acked"])
            self.assertEqual(st["inbox"], {})
        # The session adopts it: the decision is settled, and only a later return to b
        # (after the run moves on) may void it.
        self.adopt_head(wt)
        st = self.cli("status")
        self.assertEqual((st["expected_head"], st["adopted_heads"]), (b, [b]))

    def test_previous_heads_cap_holds_for_adoptions(self):
        # The adopt path trims previous_heads to the same 8-entry cap a push uses.
        self.cli("start")
        wt = self.worker()
        history = ["%064x" % i for i in range(9)]
        self.edit_state(previous_heads=history)
        self.git("commit", "-q", "--allow-empty", "-m", "external")
        new = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=new)
        self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.adopt_head(wt)
        st = self.cli("status")
        self.assertEqual(len(st["previous_heads"]), 8)
        self.git("reset", "-q", "--hard", new, cwd=wt)
        self.assertIn(self.head, st["previous_heads"])

    def test_dismissed_review_dead_letters_the_queued_reply(self):
        # A dismissal reuses the body: a body-only digest would answer a thread that
        # no longer blocks.
        self.cli("start")
        self.stage_fix(self.worker(), replies=[{"to": 10, "kind": "review", "body": "Done."}])
        self.cli("apply-handoff")
        self.write_marker()
        self.routes({"GET repos/o/r/pulls/1/reviews/10": {"id": 10, "user": AUTHOR,
                                                          "body": "finding", "state": "DISMISSED"}})
        out = self.cli("push-and-reply")
        self.assertEqual(out["result"], "pushed")
        self.assertEqual([d["reason"] for d in out["replies_dead"]],
                         ["reply target review 10 changed or was deleted since staging"])
        self.assertNotIn("review:10", self.cli("status")["replied"])

    def test_recovered_reply_receipt_survives_the_handoff(self):
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}],
                     "GET repos/o/r/pulls/1/reviews/30": {"id": 30, "user": AUTHOR,
                                                          "state": "CHANGES_REQUESTED", "body": "v1"}})
        self.cli("start")
        self.stage_fix(self.worker(), replies=[{"to": 30, "kind": "review", "body": "Done."}])
        self.cli("apply-handoff")
        self.write_marker()
        # The crash between GitHub accepting the reply and the save: the tagged reply
        # is already on GitHub when the retry runs.
        self.routes({"GET repos/o/r/issues/1/comments": [
            {"id": 500, "user": {"login": "babysit-pr", "id": SELF},
             "body": "Done.\n\n<!-- babysit-pr reply-to:review:30 -->\n" + P.SIGNATURE}]})
        out = self.cli("push-and-reply")
        self.assertEqual(out["replies_posted"], ["review:30"])
        self.assertIsNone(self.cli("status")["pending_handoff"])
        # The receipt is in the run's replied set, not only on the cleared handoff:
        # the next projection must not revive review:30 as unanswered work.
        self.assertIn("review:30", self.cli("status")["replied"])

    def test_start_error_names_no_push_url(self):
        self.git("remote", "add", "elsewhere", "https://token@elsewhere.example/o/other.git")
        self.git("config", "branch.topic.remote", "elsewhere")
        self.git("config", "remote.elsewhere.pushurl",
                 "https://secret-token@elsewhere.example/o/other.git")
        out = self.cli("start", rc=2)
        self.assertIn("elsewhere", out["reason"])
        self.assertNotIn("secret-token", out["reason"])

    def test_stale_worker_checkout_cannot_wait(self):
        self.cli("start")
        wt = self.worker()
        # A relaunch rebinds the run to the fresh worktree; the replaced worker must
        # not keep polling, renewing the heartbeat or issuing writes.
        self.edit_state(worker_dir="/nonexistent/relaunched-worktree")
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt, rc=1)
        self.assertIn("not the run's current worker worktree", out["reason"])

    def test_apply_resumes_after_crash_between_apply_and_commit(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        # Simulate a crash right after the staged tree was applied: intent flag set,
        # handoff tree in the index and worktree, no commit. The retry must resume,
        # not refuse its own edit.
        subprocess.run(["git", "read-tree", "--reset", "-u",
                        self.cli("status")["pending_handoff"]["tree"]],
                       cwd=self.repo, check=True)
        self.edit_state(pending_handoff=dict(self.cli("status")["pending_handoff"], applying=True))
        out = self.cli("apply-handoff")
        self.assertEqual(out["result"], "committed")
        self.assertNotIn("applying", self.cli("status")["pending_handoff"])

    def test_dead_reply_is_dead_lettered_not_stranding(self):
        self.cli("start")
        wt = self.worker()
        self.assertEqual(self.stage_fix(wt)["files"], ["ddprof-lib/src/main/cpp/a.cpp"])
        commit = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.routes({"GET repos/o/r/pulls/1/comments": []})
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/comments/10/replies": ["gh: HTTP 404", 1]}, f)
        out = self.cli("push-and-reply")
        self.assertEqual(out["replies_posted"], [])
        self.assertEqual(out["replies_dead"][0]["to"], 10)
        st = self.cli("status")
        self.assertEqual(st["status"], "running")
        self.assertEqual(st["pushed"], [commit])
        # The dead reply is recorded in the run log, and the remaining replies were not
        # stranded behind it (none queued here).
        self.assertTrue(any("reply-dead" == e["tag"] for e in st["run_log"]))
        # The rejection survives the handoff's clearing and rides the stop summary.
        self.assertEqual(self.cli("stop", "--reason", "x")["summary"]["replies_dead"][0]["to"], 10)

    def test_fix_flow_pushes_before_replying(self):
        self.cli("start")
        wt = self.worker()
        self.assertEqual(self.stage_fix(wt)["files"], ["ddprof-lib/src/main/cpp/a.cpp"])
        self.assertEqual(self.cli("start", rc=4)["result"], "handoff_pending")
        self.assertEqual(self.cli("push-and-reply", rc=1)["result"], "refused")
        commit = self.cli("apply-handoff")["commit"]
        out = self.cli("push-and-reply", rc=1)
        self.assertIn("review marker", out["reason"])
        self.assertEqual(self.git("rev-parse", "origin/topic"), self.head)
        self.write_marker()
        n = len(self.calls())
        out = self.cli("push-and-reply")
        self.assertEqual(out["commit"], commit)
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], commit)
        replies = [c for c in self.calls()[n:] if c["key"] == "POST repos/o/r/pulls/1/comments/10/replies"]
        self.assertEqual(len(replies), 1)
        self.assertEqual([c["key"] for c in self.calls()[n:]].count("GET repos/o/r/pulls/1/comments"), 1)
        self.assertIn(commit[:9], replies[0]["body"]["body"])
        self.assertTrue(replies[0]["body"]["body"].endswith(P.SIGNATURE))
        st = self.cli("status")
        self.assertEqual((st["status"], st["expected_head"], st["fix_rounds_used"]), ("running", commit, 1))
        self.assertIn("\ngpgsig ", self.git("cat-file", "commit", commit))
        self.assertEqual(self.cli("start")["result"], "resumed")

    def test_lease_rejection_posts_no_reply(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        other = os.path.join(self.tmp, "other")
        sh("git", "clone", "-q", "-b", "topic", self.origin, other, cwd=self.tmp)
        sh("git", "-c", "user.email=x@x", "-c", "user.name=x", "commit", "-q", "--allow-empty", "-m", "x", cwd=other)
        sh("git", "push", "-q", "origin", "topic", cwd=other)
        out = self.cli("push-and-reply", rc=1)
        self.assertIn("push refused", out["reason"])
        self.assertFalse([c for c in self.calls() if c["key"].endswith("/replies")])
        self.assertEqual(self.cli("status")["pending_handoff"]["phase"], "committed")

    def test_leased_send_loses_race_after_intent_save(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        candidate = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.git("commit", "--allow-empty", "-qm", "parallel update", cwd=wt)
        rival = self.git("rev-parse", "HEAD", cwd=wt)
        mod = self.load_cli()
        real = mod.run

        def race(cmd, *args, **kwargs):
            if cmd[:2] == ["git", "push"]:
                self.git("push", "-q", "origin", rival + ":refs/heads/topic")
            return real(cmd, *args, **kwargs)

        with unittest.mock.patch.object(mod, "run", race), contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(mod.main(["push-and-reply", "--pr", "1"]), 1)
        self.assertIn("push not confirmed", json.loads(out.getvalue())["reason"])
        self.routes({}, head=rival)
        self.assertIn("PR head moved", self.cli("push-and-reply", rc=1)["reason"])
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"]["candidate"], st["fix_rounds_used"], st["pushed"]),
                         (candidate, 0, []))
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], rival)
        self.assertFalse([c for c in self.calls() if c["key"].endswith("/replies")])

    def test_interrupted_replies_resume_without_repush(self):
        self.cli("start")
        replies = [{"to": 10, "kind": "inline", "body": "Fixed in {commit}."},
                   {"to": 11, "kind": "inline", "body": "Also {commit}."}]
        self.stage_fix(self.worker(), replies=replies)
        self.cli("apply-handoff")
        self.write_marker()
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/comments/11/replies": ["gh: HTTP 500", 1]}, f)
        self.cli("push-and-reply", rc=2)
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"]["phase"], st["pending_handoff"]["posted"]),
                         ("pushed", ["inline:10"]))
        self.assertEqual(self.cli("stop", "--reason", "x", rc=1)["result"], "refused")
        self.cli("push-and-reply")
        keys = [c["key"] for c in self.calls()]
        self.assertEqual(keys.count("POST repos/o/r/pulls/1/comments/10/replies"), 1)
        self.assertEqual(keys.count("POST repos/o/r/pulls/1/comments/11/replies"), 2)

    def test_unsigned_commit_refused_and_tree_restored(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.git("config", "commit.gpgsign", "false")
        self.assertIn("unsigned", self.cli("apply-handoff", rc=1)["reason"])
        self.assertEqual((self.git("rev-parse", "HEAD"), self.git("status", "--porcelain", "--untracked-files=no")),
                         (self.head, ""))
        self.git("config", "commit.gpgsign", "true")
        self.assertEqual(self.cli("apply-handoff")["result"], "committed")

    def test_apply_adopts_commit_left_by_crash(self):
        self.cli("start")
        self.stage_fix(self.worker())
        with open(self.state_path()) as f:
            tree = json.load(f)["pending_handoff"]["tree"]
        self.git("read-tree", "--reset", "-u", tree)
        self.git("commit", "-qm", "Fix a")
        out = self.cli("apply-handoff")
        self.assertEqual((out["result"], out["commit"]), ("adopted", self.git("rev-parse", "HEAD")))
        self.assertEqual(self.cli("status")["pending_handoff"]["phase"], "committed")

    def test_last_round_below_cap_pushes(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        self.edit_state(fix_rounds_used=1)
        self.assertEqual(self.cli("push-and-reply")["fix_rounds_left"], 0)

    def test_round_cap_reached(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        self.edit_state(fix_rounds_used=2)
        self.assertIn("round cap", self.cli("push-and-reply", rc=1)["reason"])

    def test_missing_trusted_ref_fails_closed(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        self.git("update-ref", "-d", "refs/remotes/origin/main")
        # push-and-reply refreshes the trusted branch itself, so a deleted tracking ref
        # is repaired before the marker check reads from it.
        out = self.cli("push-and-reply")
        self.assertEqual(out["result"], "pushed")

    def test_empty_bot_allowlist_fails_closed(self):
        self.cli("start")
        self.git("checkout", "-q", "main")
        self.write(".github/scripts/bits_review_gate_policy.py", "TRUSTED_BOT_IDS = compute()\n")
        self.git("commit", "-qam", "drift")
        self.git("push", "-q", "origin", "main")
        self.assertIn("TRUSTED_BOT_IDS", self.cli("wait", "--immediate", "--max-wait", "0", rc=2)["reason"])

    def test_reviewers_limited_to_blocking_authors(self):
        self.cli("start")
        wt = self.worker()
        self.assertIn("CHANGES_REQUESTED", self.stage_fix(wt, reviewers=["eve"], rc=1)["reason"])
        self.routes({"GET repos/o/r/pulls/1/reviews": [
            {"id": 1, "user": WRITER, "state": "CHANGES_REQUESTED"},
            {"id": 2, "user": WRITER, "state": "COMMENTED"}]})
        self.stage_fix(wt, reviewers=["bob"])
        self.assertEqual(self.cli("status")["pending_handoff"]["reviewers"], ["bob"])

    def test_reviewer_whose_latest_review_approves_no_longer_blocks(self):
        self.cli("start")
        wt = self.worker()
        self.routes({"GET repos/o/r/pulls/1/reviews": [
            {"id": 1, "user": WRITER, "state": "CHANGES_REQUESTED"},
            {"id": 2, "user": WRITER, "state": "APPROVED"}]})
        out = self.stage_fix(wt, reviewers=["bob"], rc=1)
        self.assertIn("may name only authors of CHANGES_REQUESTED", out["reason"])
        self.assertIsNone(self.cli("status")["pending_handoff"])

    def test_resolve_decision_adopts_new_head(self):
        self.cli("start")
        self.write(os.path.join(self.tmp, "sum"), "head moved\n", root="/")
        self.cli("stage-handoff", "--kind", "decision", "--summary-file", os.path.join(self.tmp, "sum"))
        self.routes({}, head="c" * 40)
        self.assertEqual(self.cli("resolve-handoff", "--note", "keep going", rc=1)["result"], "refused")
        self.assertEqual(self.cli("status")["expected_head"], self.head)
        self.cli("resolve-handoff", "--note", "keep going", "--adopt-head")
        st = self.cli("status")
        self.assertEqual((st["status"], st["expected_head"], st["heartbeat_at"]), ("running", "c" * 40, 0))

    def test_stop_guards_unpushed_fix(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.assertIn("not pushed", self.cli("stop", "--reason", "x", rc=1)["reason"])

    def test_stop_reports_staged_handoff(self):
        self.cli("start")
        self.stage_fix(self.worker())
        out = self.cli("stop", "--reason", "x")
        self.assertEqual(self.git("cat-file", "-t",
                                  out["summary"]["pending_handoff"]["tree"]), "tree")
        # The staged tree is pinned with a ref so a gc cannot prune it while the
        # handoff waits for the session.
        self.assertEqual(self.git("rev-parse", "refs/babysit-pr/pr-1-handoff^{tree}"),
                         out["summary"]["pending_handoff"]["tree"])

    def test_apply_drops_the_handoff_pin(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.assertEqual(self.git("for-each-ref", "refs/babysit-pr/pr-1-handoff",
                                  "--format=%(refname)"), "")

    def test_failed_status_post_is_retried_by_wait(self):
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/issues/1/comments": ["gh: HTTP 502", 1]}, f)
        self.assertEqual(self.cli("start")["status_update"], "deferred")
        st = self.cli("status")
        self.assertEqual((st["status"], st["status_comment_id"], st["status_dirty"]), ("running", None, True))
        self.cli("wait", "--immediate", "--max-wait", "0")
        st = self.cli("status")
        self.assertTrue(st["status_comment_id"])
        self.assertFalse(st["status_dirty"])

    def test_non_404_error_naming_404_is_not_not_found(self):
        self.cli("start")
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"GET repos/o/r/collaborators/bob/permission": ["gh: id 404 rate limited (HTTP 403)", 3]}, f)
        self.routes({"GET repos/o/r/pulls/1/comments": [{"id": 10, "user": WRITER, "body": "bug"}]})
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0", rc=2)["result"], "error")

    def test_withdrawn_optin_failure_is_not_red_and_never_rerun(self):
        # The PR no longer carries test:fuzz: the failing opt-in check is stale by
        # intent — not red, never retried, and it does not keep the run from green.
        self.cli("start")
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head:
                     {"check_runs": [self.gha_run("fuzz", "failure", run_id=77)]},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head}}, labels=[])
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["facts"]["ci"], "green")
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        self.assertNotIn("ci_red", [e["kind"] for e in out.get("events", [])])

    def test_unreadable_labels_keep_the_optin_failure_red_but_unrerunnable(self):
        self.cli("start")
        runs = [self.gha_run("test-release / cell", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head}})
        # Labels unreadable: the snapshot pr carries no labels key.
        with open(os.path.join(self.gh_dir, "routes.json")) as f:
            routes = json.load(f)
        routes["GET repos/o/r/pulls/1"].pop("labels")
        with open(os.path.join(self.gh_dir, "routes.json"), "w") as f:
            json.dump(routes, f)
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["facts"]["ci"], "red")
        self.assertIn("ci_red", [e["kind"] for e in out["events"]])
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])

    def test_rerun_refused_while_a_newer_run_of_the_same_workflow_is_in_flight(self):
        # rerun-failed-jobs re-enters the failed run's concurrency groups; a newer
        # in-flight run of the same workflow holds them and the rerun would cancel it.
        self.cli("start")
        runs = [self.gha_run("j", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77":
                     {"head_sha": self.head, "workflow_id": 100, "run_started_at": "2026-01-01T00:00:00Z"},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "j", "conclusion": "failure"}],
                     "GET repos/o/r/actions/runs":
                     [{"workflow_id": 100, "status": "in_progress",
                       "run_started_at": "2026-01-02T00:00:00Z"}]})
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        self.assertEqual(self.cli("status")["retried_runs"], [])
        # The in-flight run finished; the next poll reruns the failed one.
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77":
                     {"head_sha": self.head, "workflow_id": 100, "run_started_at": "2026-01-01T00:00:00Z"},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "j", "conclusion": "failure"}],
                     "GET repos/o/r/actions/runs": []})
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["retried_runs"], [77])

    def test_rerun_refused_when_the_run_does_not_name_this_pr(self):
        # The check list is commit-scoped: a run of another PR on the same head SHA
        # must not be rerun with this PR's labels authorizing it.
        self.cli("start")
        runs = [self.gha_run("j", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77":
                     {"head_sha": self.head, "pull_requests": []}})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        self.assertIn("ci_red", [e["kind"] for e in out["events"]])

    def test_rerun_authorization_reads_the_run_job_list(self):
        # A newer same-SHA success supersedes the older ASan failure in the verdict
        # rollup, but the rerun of run 77 would still re-execute its failed ASan job
        # with the ORIGINAL event's label snapshot — so authorization reads the run's
        # complete job list, not the rollup.
        self.cli("start")
        runs = [self.gha_run("test-release / cell", "failure", run_id=77, job=1),
                self.gha_run("test-asan / cell", "failure", run_id=77, job=2),
                dict(self.gha_run("test-asan / cell", "success", run_id=78, job=3),
                     started_at="2026-01-02T00:00:00Z")]
        base = {"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                "GET repos/o/r/actions/runs/77": {"head_sha": self.head, "workflow_id": 100},
                "GET repos/o/r/actions/runs/78": {"head_sha": self.head, "workflow_id": 100},
                "GET repos/o/r/actions/runs/77/jobs":
                [{"id": 1, "name": "test-release / cell", "conclusion": "failure"},
                 {"id": 2, "name": "test-asan / cell", "conclusion": "failure"}]}
        self.routes(base, labels=["test:release"])
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        # With the label admitted, the same state reruns the run.
        self.routes(base)
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["retried_runs"], [77])

    def test_rerun_authorization_reads_every_job_page(self):
        # A baseline failure on page one nominates the run; the withdrawn-label job
        # hides on page two with a non-`failure` conclusion — both escape an
        # unpaginated failure-only read, and rerun-failed-jobs would restore
        # coverage the PR withdrew.
        self.cli("start")
        runs = [self.gha_run("j2", "failure", run_id=77, job=1),
                self.gha_run("test-asan / cell", "failure", run_id=77, job=2)]
        jobs = [[{"id": 1, "name": "j2", "conclusion": "failure"}],
                [{"id": 2, "name": "test-asan / cell", "conclusion": "timed_out"}]]
        base = {"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                "GET repos/o/r/actions/runs/77": {"head_sha": self.head, "workflow_id": 100},
                "GET repos/o/r/actions/runs/77/jobs": jobs}
        self.routes(base, labels=[])
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        # The reads ask gh for every page and extract the jobs array.
        job_calls = [c for c in self.calls() if c["key"] == "GET repos/o/r/actions/runs/77/jobs"]
        self.assertTrue(job_calls)
        self.assertTrue(all(c["paginate"] and c["jq"] == ".jobs[]" for c in job_calls))
        # With the label admitted, the same state reruns the run.
        self.routes(base)
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["retried_runs"], [77])

    def test_rerun_once_per_run_and_recorded_on_failure(self):
        self.cli("start")
        runs = [self.gha_run("j%d" % i, "failure", run_id=77, job=i) for i in range(3)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "j0", "conclusion": "failure"},
                      {"id": 2, "name": "j1", "conclusion": "failure"},
                      {"id": 3, "name": "j2", "conclusion": "failure"}]})
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/actions/runs/77/rerun-failed-jobs": ["gh: HTTP 502", 1]}, f)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0", rc=2)["result"], "error")
        self.assertEqual(self.cli("status")["retried_runs"], [77])
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sorted(e["check"] for e in out["events"]), ["j0", "j1", "j2"])
        keys = [c["key"] for c in self.calls()]
        self.assertEqual(keys.count("POST repos/o/r/actions/runs/77/rerun-failed-jobs"), 1)

    def rerun_with_live_pr(self, live):
        """One wait whose rerun was authorized against the snapshot head; the live PR
        re-read after authorization returns live(res) (or raises). Asserts the rerun was
        neither posted nor consumed, then that an unchanged PR reruns the run."""
        self.cli("start")
        runs = [self.gha_run("j", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "j", "conclusion": "failure"}]})
        mod = self.load_cli()
        real = mod.gh_api
        authorized = []

        def gh(path, *args, **kw):
            res = real(path, *args, **kw)
            if path.startswith("repos/o/r/actions/runs/77/jobs"):
                authorized.append(path)  # verify_run done: the PR changes now
            elif path == "repos/o/r/pulls/1" and authorized:
                res = live(mod, res)
            return res
        with unittest.mock.patch.object(mod, "gh_api", gh), \
                contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(mod.main(["wait", "--pr", "1", "--immediate", "--max-wait", "0"]), 0)
        self.assertTrue(authorized)
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        st = self.cli("status")
        self.assertEqual(st["retried_runs"], [])
        # The poll itself completed: its projection and next poll time were saved.
        self.assertEqual(st["polled_head"], self.head)
        self.assertGreater(st["next_poll_at"], 0)
        # Without the change the same state reruns the run.
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertTrue([c for c in self.calls()
                         if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])
        return st

    def test_rerun_rechecks_the_live_head_before_posting(self):
        # A push lands after the snapshot authorized the rerun: the rerun of the old
        # head's run would re-enter the per-PR concurrency group and cancel the new
        # head's CI. The live re-read refuses it and leaves the retry unconsumed.
        self.rerun_with_live_pr(lambda mod, res: dict(res, head=dict(res["head"], sha="b" * 40)))

    def test_rerun_rechecks_the_live_state_before_posting(self):
        # The PR closes at the watched head after the snapshot authorized the rerun:
        # the live re-read refuses the write even though the head did not move.
        self.rerun_with_live_pr(lambda mod, res: dict(res, state="closed"))

    def test_rerun_live_reread_failure_skips_the_rerun(self):
        # A failed live re-read is a skipped rerun, not an aborted poll: no write
        # without a successful recheck, and the retry stays unconsumed.
        def fail(mod, res):
            raise mod.EnvError("gh api GET repos/o/r/pulls/1 failed: HTTP 502")
        st = self.rerun_with_live_pr(fail)
        self.assertIn("live PR re-read failed", " ".join(e["fact"] for e in st["run_log"]))

    def test_rerun_live_reread_out_of_budget_skips_the_rerun(self):
        # The re-read runs under the wait slice budget: a read the budget cuts short
        # skips the rerun and still saves the poll instead of discarding it.
        def out_of_time(mod, res):
            raise mod.OutOfTime(started=True)
        st = self.rerun_with_live_pr(out_of_time)
        self.assertIn("budget exhausted", " ".join(e["fact"] for e in st["run_log"]))

    def test_rerun_skipped_when_the_cap_lands_after_the_reread(self):
        # The run's cap lands between the live re-read and the POST: the write would
        # outlive the run. The guard skips the rerun and keeps the retry unconsumed.
        real_time = time.time

        def cap_lands(mod, res):
            mod.time.time = lambda: 10 ** 12
            return res

        try:
            self.rerun_with_live_pr(cap_lands)
        finally:
            time.time = real_time

    def test_rerun_failure_does_not_consume_an_edited_comment(self):
        self.cli("start")
        comment_url = "GET repos/o/r/issues/1/comments"
        original = {"id": 20, "user": AUTHOR, "body": "initial report"}
        self.routes({comment_url: [original]})
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.cli("ack", self.queued_key("comment:20"))
        edited = dict(original, body="edited report")
        self.routes({comment_url: [edited], "GET repos/o/r/commits/%s/check-runs" % self.head:
                     {"check_runs": [self.gha_run("fuzz", "failure", run_id=77)]},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head, "workflow_id": 100},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "fuzz", "conclusion": "failure"}]})
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/actions/runs/77/rerun-failed-jobs": ["gh: HTTP 502", 1]}, f)
        self.assertIn("HTTP 502", self.cli("wait", "--immediate", "--max-wait", "0", rc=2)["reason"])
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual([ev["body"] for ev in out["events"] if ev["kind"] == "comment_updated"], [edited["body"]])

    def test_cancelled_workflow_run_is_not_rerun(self):
        # A cancelled run was superseded by its concurrency group: rerunning it would
        # cancel the live run, so the failure is surfaced, never written.
        self.cli("start")
        runs = [self.gha_run("j", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head, "conclusion": "cancelled"}})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sorted(e["check"] for e in out["events"]), ["j"])
        self.assertEqual(self.cli("status")["retried_runs"], [])
        self.assertFalse([c for c in self.calls()
                          if c["key"] == "POST repos/o/r/actions/runs/77/rerun-failed-jobs"])

    def test_landed_push_recovers_from_the_committed_phase(self):
        # The fix was committed in this checkout and an operator pushed it out of
        # band; the recovery must confirm the landing from the committed phase, not
        # only from an interrupted pushing intent.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        self.stage_fix(self.worker(), ack=[key])
        self.cli("apply-handoff")
        self.write_marker()
        candidate = self.cli("status")["pending_handoff"]["commit"]
        self.git("push", "-q", "origin", "%s:refs/heads/topic" % candidate)
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v2"}]},
                    head=candidate)
        out = self.cli("push-and-reply")
        self.assertEqual(out["commit"], candidate)
        self.assertEqual((self.cli("status")["pending_handoff"], self.cli("status")["fix_rounds_used"]),
                         (None, 1))
        self.assertEqual(len([c for c in self.calls() if c["key"].endswith("/replies")]), 1)

    def test_already_running_rerun_is_retried_later(self):
        self.cli("start")
        runs = [self.gha_run("j", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "j", "conclusion": "failure"}]})
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/actions/runs/77/rerun-failed-jobs":
                       ["gh: This workflow is already running (HTTP 403)", 1]}, f)
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["retried_runs"], [])
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["retried_runs"], [77])

    def test_failed_bits_trigger_is_retried(self):
        self.cli("start")
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head:
                     {"check_runs": [{"name": "b", "status": "completed", "conclusion": "success"}]}})
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/issues/1/comments": ["gh: HTTP 502", 1]}, f)
        self.cli("wait", "--immediate", "--max-wait", "0", rc=2)
        self.assertEqual(self.cli("status")["bits_triggered"], [])
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["bits_triggered"], [self.head])

    def test_push_already_landed_is_adopted(self):
        self.cli("start")
        self.stage_fix(self.worker())
        commit = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.git("push", "-q", "origin", "HEAD:topic")
        self.assertEqual(self.cli("push-and-reply")["commit"], commit)
        self.assertIn("POST repos/o/r/pulls/1/comments/10/replies", [c["key"] for c in self.calls()])

    def test_rebase_handoff_requires_rebase(self):
        self.cli("start")
        self.write(os.path.join(self.tmp, "sum"), "conflict\n", root="/")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"))
        self.write_marker()
        self.assertIn("not rebased", self.cli("push-and-reply", rc=1)["reason"])

    def test_adoption_rejects_different_content(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 3;\n")
        self.git("commit", "-qam", "other")
        self.assertIn("not the handoff base", self.cli("apply-handoff", rc=1)["reason"])

    def test_adoption_refused_for_a_foreign_commit(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.write("AGENTS.md", "operator edit\n")
        self.git("commit", "-qam", "other")
        self.assertIn("not the handoff base", self.cli("apply-handoff", rc=1)["reason"])

    def test_issue_reply_is_idempotent(self):
        self.cli("start")
        self.deliver_event("issue", 20)
        self.deliver_event("issue", 21)
        own = {"id": 50, "user": {"id": SELF}, "body": "x\n\n<!-- babysit-pr reply-to:20 -->\n" + P.SIGNATURE}
        quoted = {"id": 51, "user": {"id": SELF},
                  "body": "quoted: <!-- babysit-pr reply-to:20 -->\n\n<!-- babysit-pr reply-to:99 -->\n"
                          + P.SIGNATURE}
        self.routes({"GET repos/o/r/issues/1/comments": [quoted]})
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        out = self.cli("reply", "--to", "20", "--kind", "issue", "--body-file", os.path.join(self.tmp, "b"))
        self.assertEqual(out["result"], "posted")
        # A tag quoted in the body is not a reply; only the footer target counts.
        posted = [c for c in self.calls() if c["key"] == "POST repos/o/r/issues/1/comments"
                  and "babysit-pr reply-to" in (c["body"] or {}).get("body", "")][-1]
        self.assertIn("reply-to:issue:20", posted["body"]["body"])
        # A genuine footer-20 reply does suppress the retry.
        self.routes({"GET repos/o/r/issues/1/comments": [own]})
        out = self.cli("reply", "--to", "20", "--kind", "issue", "--body-file", os.path.join(self.tmp, "b"))
        self.assertEqual(out["result"], "already_replied")
        self.routes({})
        self.cli("reply", "--to", "21", "--kind", "issue", "--body-file", os.path.join(self.tmp, "b"))
        posted = [c for c in self.calls() if c["key"] == "POST repos/o/r/issues/1/comments"][-1]
        self.assertIn("reply-to:issue:21 -->\n" + P.SIGNATURE, posted["body"]["body"])

    def test_stop_summary_lists_acked_events(self):
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/1/comments": [{"id": 10, "user": AUTHOR, "body": "bug"}]})
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("thread:10")
        self.cli("ack", key)
        self.assertIn(key, self.cli("stop", "--reason", "x")["summary"]["acked"])

    def test_green_done_waits_for_inbox(self):
        self.cli("start")
        green = {"GET repos/o/r/commits/%s/check-runs" % self.head:
                 {"check_runs": [{"name": "b", "status": "completed", "conclusion": "success"}]},
                 "GET repos/o/r/commits/%s/status" % self.head:
                 {"statuses": [{"context": P.BITS_CONTEXT, "state": "success"}]}}
        self.routes(dict(green, **{"GET repos/o/r/issues/1/comments": [{"id": 20, "user": AUTHOR, "body": "q?"}]}))
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "action_needed")
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual((out["outcome"], self.cli("status")["status"]), ("action_needed", "running"))
        self.cli("ack", self.queued_key("comment:20"))
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "green_done")

    def test_signature_in_message_is_not_a_signature(self):
        self.cli("start")
        self.stage_fix(self.worker())
        with open(self.state_path()) as f:
            st = json.load(f)
        st["pending_handoff"]["message"] = "Fix a\n\ngpgsig fake\n"
        with open(self.state_path(), "w") as f:
            json.dump(st, f)
        self.git("config", "commit.gpgsign", "false")
        self.assertIn("unsigned", self.cli("apply-handoff", rc=1)["reason"])

    def test_push_refused_after_cap(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        self.edit_state(deadline_at=1)
        self.assertIn("two-hour cap", self.cli("push-and-reply", rc=1)["reason"])
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)

    def test_replies_recover_after_cap_when_push_landed(self):
        self.cli("start")
        commit = self.stage_fix(self.worker()) and self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.git("push", "-q", "origin", "HEAD:topic")
        self.edit_state(deadline_at=1)
        self.assertEqual(self.cli("push-and-reply")["commit"], commit)
        self.assertIn("POST repos/o/r/pulls/1/comments/10/replies", [c["key"] for c in self.calls()])

    def test_write_needs_full_timeout_left(self):
        mod = self.load_cli()
        mod._budget_end = mod.time.time() + 30
        with self.assertRaises(mod.OutOfTime) as cm:
            mod.run(["true"], 60, whole=True)
        self.assertFalse(cm.exception.started)
        self.assertEqual(mod.run(["true"], 60)[0], 0)
        n = len(self.calls())
        with self.assertRaises(mod.OutOfTime) as cm:
            mod.gh_api("repos/o/r/issues/1/comments", "POST", {"body": "x"})
        self.assertEqual((cm.exception.started, self.calls()[n:]), (False, []))

    def test_no_poll_once_slice_ended(self):
        self.cli("start")
        self.edit_state(next_poll_at=0)
        n = len(self.calls())
        self.assertEqual(self.cli("wait", "--max-wait", "0")["outcome"], "continue")
        self.assertEqual(self.calls()[n:], [])

    def load_cli(self):
        spec = importlib.util.spec_from_file_location("babysit_pr_cli", os.path.join(UTILS, "babysit-pr.py"))
        mod = importlib.util.module_from_spec(spec)
        old = dict(os.environ)
        os.environ.update(self.env)
        self.addCleanup(lambda: (os.environ.clear(), os.environ.update(old)))
        cwd = os.getcwd()
        os.chdir(self.repo)
        self.addCleanup(os.chdir, cwd)
        spec.loader.exec_module(mod)
        return mod

    def test_budget_caps_every_call(self):
        mod = self.load_cli()
        mod._budget_end = mod.time.time() + 1.5
        with self.assertRaises(mod.OutOfTime) as cm:
            mod.run(["sleep", "5"], 60)
        self.assertTrue(cm.exception.started)
        mod._budget_end = mod.time.time() - 1
        with self.assertRaises(mod.OutOfTime) as cm:
            mod.run(["true"], 60)
        self.assertFalse(cm.exception.started)

    def test_budget_exhaustion_ends_slice_and_keeps_rerun_retriable(self):
        self.cli("start")
        runs = [self.gha_run("j", "failure", run_id=77)]
        self.routes({"GET repos/o/r/commits/%s/check-runs" % self.head: {"check_runs": runs},
                     "GET repos/o/r/actions/runs/77": {"head_sha": self.head},
                     "GET repos/o/r/actions/runs/77/jobs":
                     [{"id": 1, "name": "j", "conclusion": "failure"}]})
        mod = self.load_cli()
        real = mod.gh_api

        def gh_api(path, method="GET", payload=None, jq=None, paginate=False, ok404=False):
            if path.endswith("/rerun-failed-jobs"):
                raise mod.OutOfTime(started=False)
            return real(path, method, payload=payload, jq=jq, paginate=paginate, ok404=ok404)
        mod.gh_api = gh_api
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(mod.main(["wait", "--pr", "1", "--immediate", "--max-wait", "0"]), 0)
        self.assertEqual(json.loads(out.getvalue()), {"outcome": "continue", "next_poll_in_s": 0})
        with open(self.state_path()) as f:
            self.assertEqual(json.load(f)["retried_runs"], [])

    def test_skipped_status_write_keeps_events_and_retries(self):
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/1/comments": [{"id": 10, "user": AUTHOR, "body": "bug"}]})
        mod = self.load_cli()
        real, calls = mod.publish_status, []

        def skipped_once(st):
            calls.append(1)
            if len(calls) == 1:
                raise mod.OutOfTime(started=False)
            real(st)
        mod.publish_status = skipped_once
        with contextlib.redirect_stdout(io.StringIO()):
            mod.main(["wait", "--pr", "1", "--immediate", "--max-wait", "0"])
        with open(self.state_path()) as f:
            st = json.load(f)
        self.assertEqual((sources(st["inbox"].values()), st["status_dirty"]), (["thread:10"], True))
        self.cli("ack", self.queued_key("thread:10"))
        with contextlib.redirect_stdout(io.StringIO()):
            mod.main(["wait", "--pr", "1", "--immediate", "--max-wait", "0"])
        with open(self.state_path()) as f:
            self.assertFalse(json.load(f)["status_dirty"])
        self.assertEqual(len(calls), 2)

    def test_failed_stop_update_is_retried(self):
        self.cli("start")
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/%d" % self.cli("status")["status_comment_id"]:
                       ["gh: HTTP 502", 1]}, f)
        self.assertEqual(self.cli("stop", "--reason", "x")["status_update"], "deferred")
        st = self.cli("status")
        self.assertEqual((st["status"], st["status_dirty"]), ("stopped", True))
        out = self.cli("wait", "--max-wait", "0")
        self.assertEqual((out["outcome"], out["summary"]["stop_reason"]), ("stopped", "x"))
        self.assertFalse(self.cli("status")["status_dirty"])
        self.cli("stop", "--reason", "x")
        patches = [c for c in self.calls() if c["key"].startswith("PATCH ")]
        self.assertEqual(len(patches), 2)

    def test_repeated_stop_retries_failed_update(self):
        self.cli("start")
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/%d" % self.cli("status")["status_comment_id"]:
                       ["gh: HTTP 502", 1]}, f)
        self.cli("stop", "--reason", "x")
        self.assertNotIn("status_update", self.cli("stop", "--reason", "x"))
        self.assertFalse(self.cli("status")["status_dirty"])

    def test_failed_status_update_keeps_command_work(self):
        self.cli("start")
        self.routes(self.bits_routes())
        self.cli("wait", "--immediate", "--max-wait", "0")
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/%d" % self.cli("status")["status_comment_id"]:
                       ["gh: HTTP 502", 1]}, f)
        out = self.cli("trigger-bits", "--head", self.head, "--reason", "x")
        self.assertEqual((out["result"], out["status_update"]), ("requested", "deferred"))
        st = self.cli("status")
        self.assertEqual((st["bits_rerequested"], st["status_dirty"]), ([self.head], True))

    def test_start_takes_over_comment_it_cannot_flip(self):
        self.cli("start")
        old = self.cli("status")["status_comment_id"]
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/%d" % old: ["gh: HTTP 502", 2]}, f)
        self.cli("stop", "--reason", "x")
        out = self.cli("start")
        self.assertNotIn("status_update", out)
        self.assertEqual(self.cli("status")["status_comment_id"], old)

    def test_deleted_status_comment_is_reposted(self):
        self.cli("start")
        old = self.cli("status")["status_comment_id"]
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/%d" % old: ["gh: Not Found (HTTP 404)", 1]}, f)
        out = self.cli("stop", "--reason", "x")
        self.assertNotIn("status_update", out)
        st = self.cli("status")
        self.assertNotEqual(st["status_comment_id"], old)
        self.assertFalse(st["status_dirty"])

    def test_takeover_candidate_deleted_before_patch_still_posts_a_new_comment(self):
        # The takeover scan finds our run's comment, but it is deleted before the PATCH:
        # a stale adopted id must not skip the new POST.
        self.cli("start")
        run_id = self.cli("status")["run_id"]
        tagged = {"id": 555, "user": {"id": SELF, "login": "alice"},
                  "body": "<!-- babysit-pr run:%s -->\n\n%s" % (run_id, P.SIGNATURE)}
        self.routes({"GET repos/o/r/issues/1/comments": [tagged]})
        self.edit_state(status_comment_id=None)
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/555": ["gh: Not Found (HTTP 404)", 1]}, f)
        self.cli("stop", "--reason", "x")
        st = self.cli("status")
        self.assertNotEqual(st["status_comment_id"], 555)
        self.assertFalse(st["status_dirty"])

    def test_start_flips_stale_comment_of_stopped_run(self):
        self.cli("start")
        old = self.cli("status")["status_comment_id"]
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"PATCH repos/o/r/issues/comments/%d" % old: ["gh: HTTP 502", 1]}, f)
        self.cli("stop", "--reason", "x")
        self.cli("start")
        patches = [c for c in self.calls() if c["key"] == "PATCH repos/o/r/issues/comments/%d" % old]
        self.assertEqual(len(patches), 2)
        self.assertIn("stopped", patches[-1]["body"]["body"])

    def test_commit_timeout_restores_base_tree(self):
        self.cli("start")
        self.stage_fix(self.worker())
        mod = self.load_cli()

        def timed_out(h, cwd=None):
            raise mod.EnvError("timed out after 120s: git commit")
        mod.commit_handoff = timed_out
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(mod.main(["apply-handoff", "--pr", "1"]), 2)
        self.assertEqual((self.git("rev-parse", "HEAD"), self.git("status", "--porcelain", "--untracked-files=no")),
                         (self.head, ""))

    def test_rebase_check_fetches_base(self):
        self.cli("start")
        other = os.path.join(self.tmp, "other")
        sh("git", "clone", "-q", self.origin, other, cwd=self.tmp)
        sh("git", "-c", "user.email=x@x", "-c", "user.name=x", "commit", "-q", "--allow-empty", "-m", "x", cwd=other)
        sh("git", "push", "-q", "origin", "main", cwd=other)
        self.write(os.path.join(self.tmp, "sum"), "conflict\n", root="/")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"))
        self.git("commit", "-q", "--allow-empty", "-m", "rebased onto the stale base")
        self.write_marker()
        self.assertIn("not rebased", self.cli("push-and-reply", rc=1)["reason"])

    def test_reply_refuses_commit_placeholder(self):
        self.cli("start")
        self.write(os.path.join(self.tmp, "b"), "Fixed in {commit}", root="/")
        out = self.cli("reply", "--to", "10", "--kind", "inline", "--body-file", os.path.join(self.tmp, "b"), rc=1)
        self.assertIn("{commit}", out["reason"])

    def test_wait_returns_inbox_until_acked(self):
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/1/comments": [{"id": 10, "user": AUTHOR, "body": "bug"}]})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(sources(out["events"]), ["thread:10"])
        self.assertEqual(self.cli("wait", "--max-wait", "0")["outcome"], "action_needed")
        self.cli("ack", out["events"][0]["key"])
        self.assertEqual(self.cli("wait", "--max-wait", "0")["outcome"], "continue")

    def test_wait_stops_on_closed_pr(self):
        self.cli("start")
        self.routes({}, pr_state="closed")
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual((out["outcome"], out["summary"]["stop_reason"]), ("stop", "PR closed"))
        self.assertFalse([c for c in self.calls() if "/labels" in c["key"]])
        self.assertEqual(self.cli("start", rc=1)["result"], "refused")

    def test_worker_marker_written_in_worktree_only(self):
        self.cli("start")
        wt = self.worker()
        self.cli("wait", "--max-wait", "0", cwd=wt)
        with open(os.path.join(wt, "build", "babysit-pr-1.json")) as f:
            self.assertEqual(json.load(f), {"pr": 1, "branch": "topic-babysit", "status": "running", "scope": []})
        self.assertFalse(os.path.exists(os.path.join(self.repo, "build")))

    def handoff_files(self, replies=None):
        for name, text in (("sum", "fix the bug\n"), ("msg", "Fix a\n"), ("rep", json.dumps(replies or []))):
            self.write(os.path.join(self.tmp, name), text, root="/")
        return ["--summary-file", os.path.join(self.tmp, "sum"), "--message-file",
                os.path.join(self.tmp, "msg"), "--replies-file", os.path.join(self.tmp, "rep")]

    def test_dead_lettered_reply_is_not_posted_again(self):
        self.cli("start")
        replies = [{"to": 10, "kind": "inline", "body": "Fixed in {commit}."},
                   {"to": 11, "kind": "inline", "body": "Also {commit}."}]
        self.stage_fix(self.worker(), replies=replies)
        self.cli("apply-handoff")
        self.write_marker()
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/comments/10/replies": ["gh: HTTP 404", 1],
                       "POST repos/o/r/pulls/1/comments/11/replies": ["gh: HTTP 500", 1]}, f)
        self.cli("push-and-reply", rc=2)  # 10 dead-lettered, 11 failed transiently
        self.assertEqual([d["key"] for d in self.cli("status")["pending_handoff"]["dead"]], ["inline:10"])
        out = self.cli("push-and-reply")
        self.assertEqual(out["replies_posted"], ["inline:11"])
        keys = [c["key"] for c in self.calls()]
        self.assertEqual(keys.count("POST repos/o/r/pulls/1/comments/10/replies"), 1)
        self.assertEqual(keys.count("POST repos/o/r/pulls/1/comments/11/replies"), 2)

    def test_same_numbered_inline_and_review_replies_both_post(self):
        self.cli("start")
        replies = [{"to": 10, "kind": "inline", "body": "Fixed in {commit}."},
                   {"to": 10, "kind": "review", "body": "Addressed in {commit}."}]
        self.stage_fix(self.worker(), replies=replies)
        self.cli("apply-handoff")
        self.write_marker()
        # The review reply fails transiently after the inline one posted; the resumed run
        # must still post it although both answer id 10.
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/issues/1/comments": ["gh: HTTP 502", 1]}, f)
        self.cli("push-and-reply", rc=2)
        self.assertEqual(self.cli("status")["pending_handoff"]["posted"], ["inline:10"])
        out = self.cli("push-and-reply")
        self.assertEqual(out["replies_posted"], ["inline:10", "review:10"])
        self.assertEqual([c["key"] for c in self.calls()].count("POST repos/o/r/pulls/1/comments/10/replies"), 1)
        review = [c for c in self.calls() if c["key"] == "POST repos/o/r/issues/1/comments"
                  and "reply-to:review:10" in (c["body"] or {}).get("body", "")]
        self.assertEqual(len(review), 2)  # the failed attempt and the resumed post

    def test_trust_anchor_is_the_default_branch_not_the_pr_base(self):
        # A PR targeting another branch must not make that branch's policy the trust source.
        self.git("checkout", "-qb", "release", "main")
        self.write(".github/scripts/bits_review_gate_policy.py", "TRUSTED_BOT_IDS = compute()\n")
        self.git("commit", "-qam", "policy without ids")
        self.git("push", "-q", "origin", "release")
        self.git("checkout", "-q", "topic")
        self.routes({}, base_ref="release")
        self.cli("start")
        self.assertEqual(self.cli("status")["trusted_branch"], "main")
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "continue")

    def test_trusted_branch_falls_back_to_the_repository_default(self):
        self.cli("start")
        self.edit_state(trusted_branch=None)
        self.routes({"GET repos/o/r": {}})
        out = self.cli("wait", "--immediate", "--max-wait", "0", rc=2)
        self.assertIn("cannot resolve the default branch of o/r", out["reason"])
        self.routes({"GET repos/o/r": {"default_branch": "main"}})
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["trusted_branch"], "main")

    def test_handoff_tree_is_byte_exact_for_non_utf8_text(self):
        self.cli("start")
        wt = self.worker()
        raw = b"int a = 2; // caf\xe9\n"  # Latin-1, not valid UTF-8
        with open(os.path.join(wt, "ddprof-lib/src/main/cpp/a.cpp"), "wb") as f:
            f.write(raw)
        self.cli("stage-handoff", "--kind", "fix", *self.handoff_files(),
                 "--scope", "ddprof-lib/src/main/cpp/a.cpp", cwd=wt)
        commit = self.cli("apply-handoff")["commit"]
        blob = subprocess.run(["git", "show", commit + ":ddprof-lib/src/main/cpp/a.cpp"],
                              cwd=self.repo, capture_output=True, check=True).stdout
        self.assertEqual(blob, raw)

    def test_resume_write_tree_timeout_refuses(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.git("read-tree", "--reset", "-u",
                 self.cli("status")["pending_handoff"]["tree"])
        self.edit_state(pending_handoff=dict(self.cli("status")["pending_handoff"], applying=True))
        mod = self.load_cli()
        real, timeouts = mod.subprocess.run, []

        def run(cmd, *a, **kw):
            if cmd[:2] == ["git", "write-tree"]:
                timeouts.append(kw.get("timeout"))
                raise subprocess.TimeoutExpired(cmd, kw.get("timeout"))
            return real(cmd, *a, **kw)

        # mod.subprocess is the process-wide module: restore it before any assertion.
        mod.subprocess.run = run
        try:
            # A timed-out write proves nothing: the crash-resume path falls back to
            # the dirty-tree refusal.
            with contextlib.redirect_stdout(io.StringIO()) as out:
                rc = mod.main(["apply-handoff", "--pr", "1"])
        finally:
            mod.subprocess.run = real
        self.assertEqual(rc, 1)
        self.assertIn("dirty with something other than this handoff", json.loads(out.getvalue())["reason"])
        self.assertEqual(len(timeouts), 1)
        self.assertEqual(timeouts[0], mod.GIT_TIMEOUT_S)

    def test_is_signed_verifies_the_signature_not_the_header(self):
        mod = self.load_cli()
        self.assertTrue(mod.is_signed(self.head))
        raw = self.git("cat-file", "commit", self.head) + "\n"
        forged = subprocess.run(["git", "hash-object", "-t", "commit", "-w", "--stdin"], cwd=self.repo,
                                input=raw.replace("\n\ntopic\n", "\n\nforged\n"), text=True,
                                capture_output=True, check=True).stdout.strip()
        self.assertIn("\ngpgsig ", self.git("cat-file", "commit", forged))
        self.assertFalse(mod.is_signed(forged))
        # A valid signature by a key outside the allowed signers is not trusted either.
        key2 = os.path.join(self.tmp, "key2")
        sh("ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", key2, cwd=self.tmp)
        self.git("-c", "user.signingkey=%s.pub" % key2, "commit", "-q", "--allow-empty", "-m", "other key")
        other = self.git("rev-parse", "HEAD")
        self.assertIn("\ngpgsig ", self.git("cat-file", "commit", other))
        self.assertFalse(mod.is_signed(other))

    def test_rebase_signature_check_skips_the_fetched_base(self):
        # The base gained a commit this run never signed; the rebased replay above it is
        # all the push adds, so only the replay's signatures count.
        self.cli("start")
        other = os.path.join(self.tmp, "other")
        sh("git", "clone", "-q", self.origin, other, cwd=self.tmp)
        sh("git", "-c", "user.email=x@x", "-c", "user.name=x", "-c", "commit.gpgsign=false",
           "commit", "-q", "--allow-empty", "-m", "upstream", cwd=other)
        sh("git", "push", "-q", "origin", "main", cwd=other)
        self.write(os.path.join(self.tmp, "sum"), "conflict\n", root="/")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"))
        self.git("fetch", "-q", "origin", "main")
        self.git("rebase", "-q", "origin/main")
        upstream = self.git("rev-parse", "origin/main")
        self.assertIn(upstream, self.git("rev-list", "%s..HEAD" % self.head).split())
        self.write_marker()
        self.assertEqual(self.cli("push-and-reply")["result"], "pushed")

    def test_push_destination_without_a_url_is_an_environment_error(self):
        mod = self.load_cli()
        with self.assertRaises(mod.EnvError) as cm:
            mod.push_destination({"remote": "nowhere"})
        self.assertIn("0 push URLs", str(cm.exception))

    def test_staging_refuses_a_failed_index_seed_or_add(self):
        self.cli("start")
        wt = self.worker()
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 2;\n", root=wt)
        mod = self.load_cli()
        os.chdir(wt)
        real = mod.run
        for verb in ("read-tree", "add"):
            def run(cmd, *a, verb=verb, **kw):
                if cmd[:2] == ["git", verb]:
                    return 1, "", "simulated %s failure" % verb
                return real(cmd, *a, **kw)
            mod.run = run
            with contextlib.redirect_stdout(io.StringIO()) as out:
                rc = mod.main(["stage-handoff", "--pr", "1", "--kind", "fix", *self.handoff_files(),
                               "--scope", "ddprof-lib/src/main/cpp/a.cpp"])
            self.assertEqual(rc, 1)
            self.assertIn("git %s failed: simulated %s failure" % (verb, verb),
                          json.loads(out.getvalue())["reason"])
            st = self.cli("status")
            self.assertEqual((st["status"], st["pending_handoff"]), ("running", None))

    def test_start_resumes_only_a_heartbeat_older_than_45_minutes(self):
        self.cli("start")
        self.edit_state(heartbeat_at=time.time() - 45 * 60 + 60)
        self.assertEqual(self.cli("start", rc=3)["result"], "live")
        self.edit_state(heartbeat_at=time.time() - 45 * 60 - 60)
        self.assertEqual(self.cli("start")["result"], "resumed")

    def test_wait_slice_is_clamped_below_the_bash_tool_timeout(self):
        mod = self.load_cli()
        seen = {}

        def loop(a, end):
            seen.update(end=end, budget=mod._budget_end)
            return 0
        mod.wait_loop = loop
        t0 = time.time()
        self.assertEqual(mod.main(["wait", "--pr", "1", "--max-wait", "10000"]), 0)
        # Eight minutes in literal seconds, under the 600 s default bash tool timeout.
        for k in ("end", "budget"):
            self.assertGreaterEqual(seen[k] - t0, 480)
            self.assertLess(seen[k] - t0, 485)

    def test_worker_writes_refuse_past_the_cap(self):
        self.cli("start")
        self.edit_state(deadline_at=time.time() - 1)
        n = len(self.calls())
        self.assertIn("two-hour cap is reached", self.cli("trigger-bits", "--head", self.head, "--reason", "r", rc=1)["reason"])
        self.write(os.path.join(self.tmp, "b"), "answer", root="/")
        out = self.cli("reply", "--to", "20", "--kind", "issue", "--body-file", os.path.join(self.tmp, "b"), rc=1)
        self.assertIn("two-hour cap is reached", out["reason"])
        self.assertFalse([c for c in self.calls()[n:] if c["key"].startswith("POST ")])

    def test_handoff_not_saved_when_the_deadline_passes_during_preparation(self):
        self.cli("start")
        wt = self.worker()
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 42;\n", root=wt)
        self.routes({"GET repos/o/r/issues/1/comments": [{"id": 30, "user": AUTHOR, "body": "fix"}]})
        self.cli("wait", "--immediate")
        mod = self.load_cli()
        os.chdir(wt)
        real_api, real_run = mod.gh_api, mod.run
        before = time.time()
        deadline = self.cli("status")["deadline_at"]
        key = self.queued_key("comment:30")
        stage = ["stage-handoff", "--pr", "1", "--kind", "fix", *self.handoff_files(),
                 "--scope", "ddprof-lib/src/main/cpp/a.cpp", "--ack", key]
        for boundary in ("reviews", "diff"):
            with self.subTest(boundary=boundary):
                now = [before]

                def api(path, method="GET", *args, **kw):
                    result = real_api(path, method, *args, **kw)
                    if boundary == "reviews" and path.split("?")[0].endswith("/reviews"):
                        now[0] = deadline
                    return result

                def run(cmd, *args, **kw):
                    result = real_run(cmd, *args, **kw)
                    if boundary == "diff" and cmd[:2] == ["git", "diff"] and "--raw" in cmd:
                        now[0] = deadline
                    return result

                with unittest.mock.patch.object(mod, "gh_api", api), \
                        unittest.mock.patch.object(mod, "run", run), \
                        unittest.mock.patch.object(mod.time, "time", side_effect=lambda: now[0]), \
                        contextlib.redirect_stdout(io.StringIO()) as out:
                    self.assertEqual(mod.main(stage), 1)
                self.assertIn("two-hour cap", json.loads(out.getvalue())["reason"])
                st = self.cli("status")
                self.assertEqual((st["status"], st["pending_handoff"]), ("running", None))
                self.assertIn(key, st["inbox"])
                self.assertFalse([name for name in os.listdir(os.path.dirname(self.state_path())) if name.endswith(".patch")])

    def test_worker_deadline_is_rechecked_after_preparatory_reads(self):
        self.cli("start")
        mod = self.load_cli()
        real_api = mod.gh_api
        before = time.time()
        deadline = self.cli("status")["deadline_at"]
        path = os.path.join(self.tmp, "body")
        self.write(path, "answer\n")
        self.routes(self.bits_routes())
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.deliver_event("issue", 20)
        for args, read_path in ((["trigger-bits", "--head", self.head, "--reason", "all reviewed"],
                                 "repos/o/r/commits/%s/status" % self.head),
                                (["reply", "--to", "20", "--kind", "issue", "--body-file", path],
                                 "repos/o/r/issues/1/comments")):
            with self.subTest(command=args[0]):
                now = [before]

                def api(path, method="GET", *a, **kw):
                    result = real_api(path, method, *a, **kw)
                    if method == "GET" and path.split("?")[0] == read_path:
                        now[0] = deadline
                    return result

                n = len(self.calls())
                with unittest.mock.patch.object(mod, "gh_api", api), \
                        unittest.mock.patch.object(mod.time, "time", side_effect=lambda: now[0]), \
                        contextlib.redirect_stdout(io.StringIO()) as out:
                    self.assertEqual(mod.main([*args, "--pr", "1"]), 1)
                self.assertIn("two-hour cap", json.loads(out.getvalue())["reason"])
                self.assertEqual(now[0], deadline)
                self.assertFalse([c for c in self.calls()[n:] if c["key"].startswith("POST ")])

    def test_final_push_gate_refuses_changes_and_keeps_only_prior_ambiguous_intent(self):
        self.cli("start")
        self.stage_fix(self.worker())
        candidate = self.cli("apply-handoff")["commit"]
        self.write_marker()
        committed = self.cli("status")["pending_handoff"]
        deadline = self.cli("status")["deadline_at"]
        mod = self.load_cli()
        real_read, real_run = mod.gh_api, mod.run
        before = time.time()

        def attempt(phase, change, base_sha=None):
            h = dict(committed, phase=phase)
            if phase == "pushing":
                h["candidate"] = candidate
            self.edit_state(pending_handoff=h)
            self.routes({}, base_sha=base_sha)
            now, reads, sends = [before], [], []

            def api(path, *args, **kw):
                data = real_read(path, *args, **kw)
                if path == "repos/o/r/pulls/1":
                    reads.append(path)
                    if len(reads) == 2:
                        if change == "read-failed":
                            raise mod.EnvError("PR read failed")
                        if change == "expired":
                            now[0] = deadline
                        if change == "closed":
                            data["state"] = "closed"
                        if change in ("base-ref", "head-sha"):
                            section, field = change.split("-")
                            data[section][field] = "e" * 40
                return data

            def run(cmd, *args, **kw):
                if cmd[:2] == ["git", "push"]:
                    sends.append(cmd)
                return real_run(cmd, *args, **kw)

            with unittest.mock.patch.object(mod, "gh_api", api), \
                    unittest.mock.patch.object(mod, "run", run), \
                    unittest.mock.patch.object(mod.time, "time", side_effect=lambda: now[0]), \
                    contextlib.redirect_stdout(io.StringIO()) as out:
                rc = mod.main(["push-and-reply", "--pr", "1"])
            return rc, h, reads, sends, json.loads(out.getvalue())

        for phase, change in (("committed", "closed"), ("committed", "base-ref"),
                              ("committed", "head-sha"), ("committed", "read-failed"),
                              ("committed", "expired"), ("pushing", "closed")):
            with self.subTest(phase=phase, change=change):
                rc, h, reads, sends, out = attempt(phase, change)
                self.assertEqual((rc, len(reads), sends),
                                 (2 if change == "read-failed" else 1, 2, []))
                st = self.cli("status")
                self.assertEqual((st["pending_handoff"], st["fix_rounds_used"], st["replied"]), (h, 0, []))
                self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)
        # A base SHA that drifted from the fetched base does not block the send: the
        # marker and ancestry checks bind the replay to the fetched base, and the lease
        # protects only the PR branch.
        rc, _, reads, sends, out = attempt("pushing", None, base_sha="e" * 40)
        self.assertEqual((rc, len(reads), len(sends), out.get("commit")), (0, 2, 1, candidate))
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], candidate)
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"], st["fix_rounds_used"], st["pushed"]), (None, 1, [candidate]))

    def test_push_stops_when_intent_save_reaches_the_exact_deadline(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        mod = self.load_cli()
        real_lock = mod.locked
        now = [time.time()]

        @contextlib.contextmanager
        def locked(pr):
            with real_lock(pr) as (box, save):
                def save_at_deadline(st):
                    save(st)
                    if st["pending_handoff"]["phase"] == "pushing":
                        now[0] = st["deadline_at"]
                yield box, save_at_deadline

        with unittest.mock.patch.object(mod, "locked", locked), \
                unittest.mock.patch.object(mod.time, "time", side_effect=lambda: now[0]), \
                contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(mod.main(["push-and-reply", "--pr", "1"]), 1)
        self.assertIn("no push attempted", json.loads(out.getvalue())["reason"])
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"]["phase"], st["fix_rounds_used"]), ("committed", 0))
        self.assertNotIn("candidate", st["pending_handoff"])
        self.cli("resolve-handoff", "--note", "No push was attempted")
        self.cli("stop", "--reason", "Start with a fresh cap")
        self.assertEqual(self.cli("start")["result"], "started")

    def test_push_stops_when_the_cap_passes_during_the_rebase_fetch(self):
        self.cli("start")
        self.write("ddprof-lib/src/main/cpp/b.cpp", "int b;\n")
        self.git("add", "ddprof-lib/src/main/cpp/b.cpp")
        self.git("commit", "-qm", "second")
        self.write(os.path.join(self.tmp, "sum"), "ok\n", root="/")
        self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"))
        self.write_marker()
        mod = self.load_cli()
        real_time, real_run, offset, fetched = mod.time, mod.run, [0], []

        class Clock:
            def __getattr__(self, name):
                return getattr(real_time, name)

            def time(self):
                return real_time.time() + offset[0]

        def run(cmd, *args, **kw):
            out = real_run(cmd, *args, **kw)
            if cmd[:2] == ["git", "fetch"]:
                fetched.append(cmd)
                offset[0] = 3 * 3600
            return out
        mod.time, mod.run = Clock(), run
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(mod.main(["push-and-reply", "--pr", "1"]), 1)
        self.assertTrue(fetched)
        self.assertIn("two-hour cap has passed", json.loads(out.getvalue())["reason"])
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)

    def test_drop_push_clears_a_confirmed_rejection(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        self.cli("apply-handoff")
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        other = os.path.join(self.tmp, "other")
        sh("git", "clone", "-q", "-b", "topic", self.origin, other, cwd=self.tmp)
        sh("git", "-c", "user.email=x@x", "-c", "user.name=x", "commit", "-q", "--allow-empty",
           "-m", "rival", cwd=other)
        sh("git", "push", "-q", "origin", "topic", cwd=other)
        self.assertIn("push outcome not recorded",
                      self.cli("resolve-handoff", "--note", "drop", rc=1)["reason"])
        out = self.cli("resolve-handoff", "--drop-push", "--note", "confirmed rejection")
        self.assertEqual(out["result"], "resolved")
        self.assertIsNone(self.cli("status")["pending_handoff"])
        # The run is live again and a later fix round can start from a clean state.
        self.assertEqual(self.cli("status")["status"], "running")
        # A landing is never dropped: the recovery path records it instead.
        self.git("reset", "-q", "--hard", self.head)
        self.git("push", "-q", "--force", "origin", "%s:refs/heads/topic" % self.head)
        self.stage_fix(wt)
        candidate = self.cli("apply-handoff")["commit"]
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        self.git("push", "-q", "--force", "origin", "%s:refs/heads/topic" % candidate)
        self.assertIn("the push landed",
                      self.cli("resolve-handoff", "--drop-push", "--note", "x", rc=1)["reason"])

    def test_drop_push_refuses_a_retryable_or_uncertain_intent(self):
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt)
        self.cli("apply-handoff")
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        # The remote never moved: the intent is retryable, not rejected.
        self.assertIn("not a confirmed rejection",
                      self.cli("resolve-handoff", "--drop-push", "--note", "x", rc=1)["reason"])
        self.assertIsNotNone(self.cli("status")["pending_handoff"])
        # An unreachable remote cannot prove a rejection either: the probe fails and
        # the intent is kept for push-and-reply.
        self.git("remote", "rename", "origin", "unreachable")
        self.assertEqual(self.cli("resolve-handoff", "--drop-push", "--note", "x", rc=2)["result"],
                         "error")
        self.assertEqual(self.cli("status")["pending_handoff"]["phase"], "pushing")
        self.git("remote", "rename", "unreachable", "origin")

    def test_drop_push_restores_the_handoffs_acked_events(self):
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        wt = self.worker()
        self.stage_fix(wt, ack=[key])
        self.cli("apply-handoff")
        self.write_marker()
        self.interrupt_push(self.load_cli(), lambda *_: None)
        other = os.path.join(self.tmp, "other")
        sh("git", "clone", "-q", "-b", "topic", self.origin, other, cwd=self.tmp)
        sh("git", "-c", "user.email=x@x", "-c", "user.name=x", "commit", "-q", "--allow-empty",
           "-m", "rival", cwd=other)
        sh("git", "push", "-q", "origin", "topic", cwd=other)
        self.cli("resolve-handoff", "--drop-push", "--note", "confirmed rejection")
        st = self.cli("status")
        # The discarded fix's findings are queued again, not reported as handled.
        self.assertIn(key, st["inbox"])
        self.assertNotIn(key, st["surfaced"])
        # The discarded handoff's pin ref goes with it.
        self.assertEqual(self.git("for-each-ref", "refs/babysit-pr/pr-1-handoff",
                                  "--format=%(refname)"), "")

    def test_resolve_drops_the_handoff_pin(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.assertEqual(self.git("for-each-ref", "refs/babysit-pr/pr-1-handoff",
                                  "--format=%(refname)"), "refs/babysit-pr/pr-1-handoff")
        self.cli("resolve-handoff", "--note", "drop")
        self.assertEqual(self.git("for-each-ref", "refs/babysit-pr/pr-1-handoff",
                                  "--format=%(refname)"), "")

    def test_decision_reply_from_the_session_checkout(self):
        # The worker binding must not lock the session out of a waiting_parent run:
        # the decision reply is the session's own step.
        self.cli("start")
        wt = self.worker()
        self.write(os.path.join(self.tmp, "sum"), "question\n", root="/")
        self.cli("stage-handoff", "--kind", "decision", "--summary-file", os.path.join(self.tmp, "sum"),
                 cwd=wt)
        self.deliver_event("inline", 10)
        self.write(os.path.join(self.tmp, "b"), "decided: option A", root="/")
        out = self.cli("reply", "--to", "10", "--kind", "inline", "--body-file", os.path.join(self.tmp, "b"))
        self.assertEqual(out["result"], "posted")

    def test_poll_bits_trigger_rechecks_the_head(self):
        self.cli("start")
        mod = self.load_cli()
        run_id = self.cli("status")["run_id"]
        moved = "c" * 40
        self.routes(dict(self.bits_routes("pending"),
                         **{"GET repos/o/r/commits/%s/check-runs" % self.head:
                            {"check_runs": [self.gha_run("g", "success")]}}))
        pr_reads = []
        real = mod.gh_api

        def gh(path, *args, **kw):
            res = real(path, *args, **kw)
            if path == "repos/o/r/pulls/1":
                pr_reads.append(res["head"]["sha"])
                if len(pr_reads) == 2:
                    res = dict(res, head=dict(res["head"], sha=moved))
            return res

        with unittest.mock.patch.object(mod, "gh_api", gh):
            # No event to deliver: the only work the poll had was the skipped trigger.
            self.assertIsNone(mod.poll_once(1, run_id))
        # The trigger was skipped for the abandoned head; the next poll surfaces the move.
        st = self.cli("status")
        self.assertNotIn(self.head, st["bits_triggered"])
        self.assertTrue(any("trigger skipped" in str(e) for e in st["run_log"]))

    def test_apply_reguards_the_staged_tree(self):
        # The handoff state is worker-writable: apply re-derives the mode, type and
        # scope guards from the staged tree itself, so a symlink staged behind the
        # driver's back is refused instead of materialized and signed.
        self.cli("start")
        self.stage_fix(self.worker())
        blob = self.git("hash-object", "-w", "--stdin", cwd=self.repo, stdin="~/.ssh/id_ed25519\n")
        # mktree builds one level at a time: wrap the symlink entry in nested trees
        # up to the repository root.
        tree = self.git("mktree", cwd=self.repo, stdin="120000 blob %s\ta.cpp\n" % blob)
        for name in ("main", "src", "ddprof-lib"):
            tree = self.git("mktree", cwd=self.repo, stdin="40000 tree %s\t%s\n" % (tree, name))
        h = self.cli("status")["pending_handoff"]
        self.edit_state(pending_handoff=dict(h, tree=tree))
        self.git("read-tree", "--reset", "-u", tree)
        self.git("commit", "-qm", "Fix a")
        self.assertIn("non-regular files", self.cli("apply-handoff", rc=1)["reason"])

    def test_start_after_stop_reports_a_staged_handoff(self):
        # A stopped run with a staged fix is not fresh: rebuilding the state would
        # silently discard the worker's tree and drafted replies.
        self.cli("start")
        self.stage_fix(self.worker())
        intent = self.cli("status")["pending_handoff"]
        self.cli("stop", "--reason", "x")
        self.assertEqual(self.cli("start", rc=4)["handoff"], intent)
        # The explicit discard path tears the handoff down: acks restored, pin dropped.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start", rc=4)
        self.cli("resolve-handoff", "--note", "abandoned")
        st = self.cli("status")
        self.assertIsNone(st["pending_handoff"])
        self.assertEqual(self.git("for-each-ref", "refs/babysit-pr/pr-1-handoff",
                                  "--format=%(refname)"), "")

    def test_resolve_restores_a_staged_fix_acks(self):
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        self.stage_fix(self.worker(), ack=[key])
        self.cli("resolve-handoff", "--note", "drop the fix")
        st = self.cli("status")
        # The discarded fix's findings are queued again, not reported as handled.
        self.assertIn(key, st["inbox"])
        self.assertNotIn(key, st["surfaced"])
        self.assertIsNone(st["pending_handoff"])

    def test_reply_refuses_an_undelivered_target(self):
        self.cli("start")
        self.write(os.path.join(self.tmp, "b"), "answer-marker-xyzzy", root="/")
        out = self.cli("reply", "--to", "99", "--kind", "issue", "--body-file", os.path.join(self.tmp, "b"), rc=1)
        self.assertIn("never delivered as an event", out["reason"])
        # Only the status comment was posted; no reply left the driver.
        self.assertFalse([c for c in self.calls() if c["key"] == "POST repos/o/r/issues/1/comments"
                          and "answer-marker-xyzzy" in (c["body"] or {}).get("body", "")])

    def test_reviewer_rerequest_retries_rate_limits(self):
        self.routes({"GET repos/o/r/pulls/1/reviews": [
            {"id": 1, "user": WRITER, "state": "CHANGES_REQUESTED"}]})
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt, reviewers=["bob"])
        self.cli("apply-handoff")
        self.write_marker()
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/requested_reviewers": ["gh: HTTP 429", 1]}, f)
        # A 429 is transient: push-and-reply aborts after the recorded landing and the
        # handoff stays alive so the next invocation retries the re-request.
        self.cli("push-and-reply", rc=2)
        h = self.cli("status")["pending_handoff"]
        self.assertEqual(h["phase"], "pushed")
        self.assertNotIn("bob", h["reviewers_done"])
        self.assertEqual(self.cli("push-and-reply")["result"], "pushed")
        self.assertIsNone(self.cli("status")["pending_handoff"])
        self.assertEqual(len([c for c in self.calls()
                              if c["key"] == "POST repos/o/r/pulls/1/requested_reviewers"]), 2)

    def test_reviewer_rerequest_retries_a_rate_limited_403_then_records_it(self):
        # A 403 is ambiguous (non-collaborator vs secondary rate limit) and cannot be
        # told apart by string: it retries, bounded, and only a 403 that stays
        # rejected past the bound is recorded terminal.
        self.routes({"GET repos/o/r/pulls/1/reviews": [
            {"id": 1, "user": WRITER, "state": "CHANGES_REQUESTED"}]})
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt, reviewers=["bob"])
        self.cli("apply-handoff")
        self.write_marker()
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/requested_reviewers": ["gh: HTTP 403", 99]}, f)
        for _ in range(3):  # attempts 1..3 are transient
            self.cli("push-and-reply", rc=2)
            self.assertIn("bob", self.cli("status")["pending_handoff"]["reviewers"])
        # The bound is spent: the rejection is recorded, the retry never repeats it.
        self.cli("push-and-reply")
        h = self.cli("status")["pending_handoff"]
        self.assertIsNone(h)
        self.assertTrue(any("re-request of bob rejected" in f for f in self.cli("status")["flags"]))
        self.assertEqual(len([c for c in self.calls()
                              if c["key"] == "POST repos/o/r/pulls/1/requested_reviewers"]), 4)

    def test_reviewer_rerequest_retries_a_server_error(self):
        # A 502 is transient: the retry must never record the login as done, or the
        # blocking reviewer would silently miss the re-request.
        self.routes({"GET repos/o/r/pulls/1/reviews": [
            {"id": 1, "user": WRITER, "state": "CHANGES_REQUESTED"}]})
        self.cli("start")
        wt = self.worker()
        self.stage_fix(wt, reviewers=["bob"])
        self.cli("apply-handoff")
        self.write_marker()
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/requested_reviewers": ["gh: HTTP 502", 1]}, f)
        self.cli("push-and-reply", rc=2)
        self.assertEqual(self.cli("push-and-reply")["result"], "pushed")
        self.assertEqual(len([c for c in self.calls()
                              if c["key"] == "POST repos/o/r/pulls/1/requested_reviewers"]), 2)

    def test_reviewer_rerequest_records_a_permanent_403(self):
        self.routes({"GET repos/o/r/pulls/1/reviews": [
            {"id": 1, "user": WRITER, "state": "CHANGES_REQUESTED"}]})
        self.cli("start")
        self.stage_fix(self.worker(), reviewers=["bob"])
        self.cli("apply-handoff")
        self.write_marker()
        with open(os.path.join(self.gh_dir, "fail.json"), "w") as f:
            json.dump({"POST repos/o/r/pulls/1/requested_reviewers": ["gh: HTTP 403", 1]}, f)
        # The first 403 is a bounded-retry transient; the second invocation succeeds.
        self.cli("push-and-reply", rc=2)
        self.cli("push-and-reply")
        self.assertIsNone(self.cli("status")["pending_handoff"])
        posts = [c for c in self.calls() if c["key"] == "POST repos/o/r/pulls/1/requested_reviewers"]
        self.assertEqual(len(posts), 2)

    def test_staging_refuses_a_rebase_at_the_round_cap(self):
        # A rebase landing charges a round too: staging one at the cap is refused
        # before the session does the expensive rebase work.
        self.cli("start")
        self.edit_state(fix_rounds_used=2)
        self.write(os.path.join(self.tmp, "sum"), "Replay topic\n")
        out = self.cli("stage-handoff", "--kind", "rebase", "--summary-file", os.path.join(self.tmp, "sum"), rc=1)
        self.assertIn("cannot push another rebase", out["reason"])

    def test_staging_cap_boundary_is_pinned(self):
        # Exactly at the cap is refused (>=, not >): one more fix can never push.
        self.cli("start")
        wt = self.worker()
        self.edit_state(fix_rounds_used=2)
        self.stage_fix(wt, rc=1)
        self.edit_state(fix_rounds_used=1)
        self.stage_fix(wt)

    def test_log_line_truncation_boundary(self):
        self.assertEqual(P._log_line({"t": "t", "tag": "g", "fact": "f" * P.MAX_FACT_CHARS}),
                         "- **t** · g · " + "f" * P.MAX_FACT_CHARS)
        self.assertEqual(P._log_line({"t": "t", "tag": "g", "fact": "f" * (P.MAX_FACT_CHARS + 1)}),
                         "- **t** · g · " + "f" * (P.MAX_FACT_CHARS - 1) + "\u2026")

    def test_resolve_accepts_a_committed_handoff_after_stop(self):
        # The deadline can stop a run whose fix is committed but unpushed; resolve is
        # the only CLI way out of that state, so it must accept the phase.
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        # stop refuses a committed fix; only the deadline path leaves the run
        # stopped with the handoff committed.
        # The run was mid-cycle when the cap passed (waiting_parent does not stop in
        # wait; a running one does).
        past = int(time.time()) - 1
        self.edit_state(status="running", heartbeat_at=past - 1, deadline_at=past)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "stopped")
        self.assertEqual(self.cli("start", rc=4)["result"], "handoff_pending")
        self.cli("resolve-handoff", "--note", "abandoned")
        self.assertIsNone(self.cli("status")["pending_handoff"])

    def test_staging_refuses_past_the_deadline(self):
        self.cli("start")
        mod = self.load_cli()
        deadline = self.cli("status")["deadline_at"]
        for name, text in (("sum", "fix the bug\n"), ("msg", "Fix a\n"),
                           ("rep", json.dumps([{"to": 10, "kind": "inline", "event": "inline:10",
                                                 "body": "x"}]))):
            self.write(os.path.join(self.tmp, name), text, root="/")
        self.git("worktree", "add", "-q", "-b", "topic-babysit", os.path.join(self.tmp, "wt"), "origin/topic")
        self.write("ddprof-lib/src/main/cpp/a.cpp", "int a = 2;\n",
                   root=os.path.join(self.tmp, "wt"))
        real_api = mod.gh_api
        with unittest.mock.patch.object(mod, "gh_api",
                                        lambda *a, **kw: real_api(*a, **kw)), \
                unittest.mock.patch.object(mod.time, "time",
                                           side_effect=lambda: deadline + 1):
            with contextlib.redirect_stdout(io.StringIO()) as out:
                mod.main(["stage-handoff", "--pr", "1", "--kind", "fix",
                          "--summary-file", os.path.join(self.tmp, "sum"),
                          "--message-file", os.path.join(self.tmp, "msg"),
                          "--replies-file", os.path.join(self.tmp, "rep"),
                          "--scope", "ddprof-lib/src/main/cpp/a.cpp"])
        self.assertIn("two-hour cap", json.loads(out.getvalue())["reason"])

    def test_status_footer_counts_this_run_only(self):
        st = {"run_log": [], "started_hhmm": "00:00", "status": "running", "facts": {},
              "replied": ["issue:1", "issue:2"], "replied_baseline": 2}
        self.assertIn("0 findings answered", P.render_status(st, "now"))
        st["replied"].append("issue:3")
        self.assertIn("1 findings answered", P.render_status(st, "now"))

    def test_status_reports_the_verified_base_remote(self):
        self.cli("start")
        st = self.cli("status")
        self.assertEqual(st["base_remote"], "origin")
        self.assertEqual(st["remote"], "origin")

    def test_push_revalidates_edited_reviews_and_reply_targets(self):
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        self.stage_fix(self.worker(), ack=[key])
        # The reviewer rewrites the finding while the session is reviewing the fix.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v2"}]})
        self.cli("apply-handoff")
        self.write_marker()
        self.assertIn("review work changed", self.cli("push-and-reply", rc=1)["reason"])
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").split()[0], self.head)

    def test_landed_push_recovers_despite_stale_review_versions(self):
        # The push landed but the process died before the landing save: the recovery
        # confirms the landing and posts the replies instead of refusing on the
        # versions the handoff acknowledged.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v1"}]})
        self.cli("start")
        self.cli("wait", "--immediate", "--max-wait", "0")
        key = self.queued_key("review:30")
        self.stage_fix(self.worker(), ack=[key])
        self.cli("apply-handoff")
        self.write_marker()
        candidate = self.cli("status")["pending_handoff"]["commit"]
        self.interrupt_push(self.load_cli(), lambda *_: None)
        self.git("push", "-q", "origin", "%s:refs/heads/topic" % candidate)
        # The reviewer rewrote the finding while the push ran.
        self.routes({"GET repos/o/r/pulls/1/reviews": [{"id": 30, "user": AUTHOR,
                                                        "state": "CHANGES_REQUESTED", "body": "v2"}]})
        out = self.cli("push-and-reply")
        self.assertEqual(out["commit"], candidate)
        st = self.cli("status")
        self.assertEqual((st["pending_handoff"], st["fix_rounds_used"]), (None, 1))
        self.assertEqual(len([c for c in self.calls() if c["key"].endswith("/replies")]), 1)

    def test_reply_target_changed_since_staging_is_dead_lettered(self):
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        self.routes({"GET repos/o/r/pulls/comments/10": {"id": 10, "user": AUTHOR,
                                                         "body": "rewritten finding"}})
        out = self.cli("push-and-reply")
        self.assertEqual(out["result"], "pushed")
        # The dead reply moved to the run summary: the handoff itself is settled.
        self.assertEqual([d["reason"] for d in self.cli("status")["replies_dead"]],
                         ["reply target inline 10 changed or was deleted since staging"])
        self.assertFalse([c for c in self.calls() if c["key"].endswith("/replies")])

    def test_stage_refuses_a_reply_target_that_is_gone(self):
        self.cli("start")
        self.routes({"GET repos/o/r/pulls/comments/10": {}})
        out = self.stage_fix(self.worker(), rc=1)
        self.assertIn("no longer exists", out["reason"])

    def test_rollback_after_a_confirmed_head_is_a_move(self):
        self.cli("start")
        self.git("commit", "-q", "--allow-empty", "-m", "moved")
        e2 = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.edit_state(expected_head=e2, previous_heads=[self.head])
        # A poll that observes the expected head closes the lag window of every
        # earlier head.
        self.routes({}, head=e2)
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(self.cli("status")["previous_heads"], [])
        # A rollback to the old head is now a real move, not lag: the worker must
        # hear about it instead of skipping the restored branch.
        self.routes({}, head=self.head)
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(out["outcome"], "action_needed")
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])

    def test_rolled_back_head_is_re_surfaced_despite_a_prior_ack(self):
        # The session already decided on this head once. A return to it after the
        # branch tip moved elsewhere is a fresh move: the old ack must not swallow
        # the event, or the run stalls on a decision nobody re-delivers.
        self.cli("start")
        self.git("commit", "-q", "--allow-empty", "-m", "moved")
        e2 = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.edit_state(expected_head=e2, previous_heads=[self.head])
        self.routes({}, head=self.head)
        # The PR view replays the old head while the branch tip still sits at the
        # expected head: lag, silent.
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "continue")
        # The branch itself rolled back: a real move, re-surfaced for a fresh decision.
        self.git("push", "-q", "--force", "origin", "%s:topic" % self.head)
        self.edit_state(surfaced=["head:" + self.head],
                        acked={"head:" + self.head: {"kind": "head_moved", "key": "head:" + self.head,
                                                     "source": "head:" + self.head, "head": self.head}})
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(out["outcome"], "action_needed")
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])
        # The void retires the head from previous_heads: a stale entry would keep a
        # later return to it in the lag treatment.
        self.assertNotIn(self.head, self.cli("status")["previous_heads"])

    def test_return_to_an_adopted_head_is_re_surfaced_across_polls(self):
        # A→B→A→B where the session acks and adopts every external move: B's first
        # ack must not swallow B's second arrival, or the head mismatch stalls the
        # run. The interleaved polls close the lag window, so previous_heads is empty.
        self.cli("start")
        self.git("commit", "-q", "--allow-empty", "-m", "moved")
        e2 = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=e2)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "action_needed")
        b_ack = {"kind": "head_moved", "key": "head:" + e2, "source": "head:" + e2, "head": e2}
        # The ack and the adoption, as resolve-handoff --adopt-head records them.
        self.edit_state(expected_head=e2, surfaced=["head:" + e2], acked={"head:" + e2: b_ack},
                        adopted_heads=[e2])
        self.routes({}, head=e2)
        self.cli("wait", "--immediate", "--max-wait", "0")
        # Back to A: a fresh move (head:A was never surfaced), acked and adopted the same way.
        self.git("push", "-q", "--force", "origin", "%s:topic" % self.head)
        self.routes({}, head=self.head)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "action_needed")
        a_ack = {"kind": "head_moved", "key": "head:" + self.head, "source": "head:" + self.head,
                 "head": self.head}
        self.edit_state(expected_head=self.head, surfaced=["head:" + e2, "head:" + self.head],
                        acked={"head:" + e2: b_ack, "head:" + self.head: a_ack},
                        adopted_heads=[e2, self.head])
        self.routes({}, head=self.head)
        self.cli("wait", "--immediate", "--max-wait", "0")
        # The PR returns to B: the branch ref proves a real move, so B's old ack must be
        # voided and the move re-surfaced for a fresh decision despite the earlier poll.
        self.git("push", "-q", "--force", "origin", "%s:topic" % e2)
        self.routes({}, head=e2)
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(out["outcome"], "action_needed")
        self.assertEqual([(e["kind"], e["head"]) for e in out["events"]], [("head_moved", e2)])

    def test_acked_head_replayed_while_the_branch_sits_at_a_third_head_keeps_its_ack(self):
        # Expected A, the PR view replays the acknowledged B, the branch ref already
        # points at C: the ref confirms neither A nor B. B's decision must survive until
        # the ref confirms B; the move the operator must hear about is C's, once the
        # PR view reports it.
        self.cli("start")
        self.git("commit", "-q", "--allow-empty", "-m", "b")
        b = self.git("rev-parse", "HEAD")
        self.git("commit", "-q", "--allow-empty", "-m", "c")
        c = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        b_ack = {"kind": "head_moved", "key": "head:" + b, "source": "head:" + b, "head": b}
        # B was decided and adopted earlier (the session has since returned to A), so the
        # probe runs and the branch ref alone keeps B's decision.
        self.edit_state(surfaced=["head:" + b], acked={"head:" + b: b_ack}, previous_heads=[],
                        adopted_heads=[b])
        self.routes({}, head=b)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "continue")
        st = self.cli("status")
        self.assertIn("head:" + b, st["acked"])
        self.assertIn("head:" + b, st["surfaced"])
        # The PR view catches up to C: that move is the one delivered.
        self.routes({}, head=c)
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual([(e["kind"], e["head"]) for e in out["events"]], [("head_moved", c)])

    def test_adopted_head_replayed_by_a_lagging_api_keeps_its_ack(self):
        # The session replaces an adopted head with its own push; while GitHub's PR view
        # still reports the adopted head, the branch tip sits at the expected head. The
        # widened rollback probe must keep this as lag: no void, no re-surfaced move.
        self.cli("start")
        self.git("commit", "-q", "--allow-empty", "-m", "moved")
        e2 = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=e2)
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.edit_state(expected_head=e2, surfaced=["head:" + e2], adopted_heads=[e2],
                        acked={"head:" + e2: {"kind": "head_moved", "key": "head:" + e2,
                                              "source": "head:" + e2, "head": e2}})
        self.git("commit", "-q", "--allow-empty", "-m", "session fix")
        e3 = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        # previous_heads is empty the way the lag-window clear leaves it: e2 is only
        # reachable through its surfaced marker.
        self.edit_state(expected_head=e3, previous_heads=[])
        self.routes({}, head=e2)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "continue")
        self.assertIn("head:" + e2, self.cli("status")["acked"])

    def test_rollback_probe_reads_only_the_exact_branch_ref(self):
        # The ls-remote pattern also matches ref-name tails, and Git lists the lookalike
        # first. Only refs/heads/topic itself is branch evidence: a lookalike at another
        # commit must neither void a decision the branch does not confirm nor suppress
        # a return the branch does confirm.
        self.cli("start")
        self.git("commit", "-q", "--allow-empty", "-m", "moved")
        e2 = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        lookalike = "refs/heads/archive/refs/heads/topic"
        self.git("--git-dir", self.origin, "update-ref", lookalike, self.head)
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/topic").splitlines()[0]
                         .split("\t")[1], lookalike)
        old_ack = {"head:" + self.head: {"kind": "head_moved", "key": "head:" + self.head,
                                         "source": "head:" + self.head, "head": self.head}}
        self.edit_state(expected_head=e2, previous_heads=[self.head],
                        surfaced=["head:" + self.head], acked=old_ack)
        # Lag: the branch sits at the expected head; only the lookalike points at the
        # replayed head. The decision stays.
        self.routes({}, head=self.head)
        self.assertEqual(self.cli("wait", "--immediate", "--max-wait", "0")["outcome"], "continue")
        st = self.cli("status")
        self.assertIn("head:" + self.head, st["acked"])
        self.assertEqual(st["previous_heads"], [self.head])
        # A genuine return: the branch is back at the old head, the lookalike elsewhere.
        self.git("--git-dir", self.origin, "update-ref", lookalike, e2)
        self.git("push", "-q", "--force", "origin", "%s:topic" % self.head)
        out = self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertEqual(out["outcome"], "action_needed")
        self.assertEqual([(e["kind"], e["head"]) for e in out["events"]], [("head_moved", self.head)])
        self.assertNotIn("head:" + self.head, self.cli("status")["acked"])

    def test_fresh_ack_for_a_returning_adopted_head_is_kept(self):
        # The session adopts B without the worker ever acknowledging B's move, then
        # adopts A, and a poll at A closes the lag window. B's return is a fresh
        # decision: once the worker acks it, the next poll must not treat that ack as a
        # stale adoption and wake the worker with the same move again.
        self.cli("start")
        wt = self.worker()
        self.git("commit", "-q", "--allow-empty", "-m", "external b")
        b = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=b)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])
        self.adopt_head(wt)
        st = self.cli("status")
        self.assertEqual((st["expected_head"], st["adopted_heads"]), (b, [b]))
        self.assertNotIn("head:" + b, st["surfaced"])
        self.git("reset", "-q", "--hard", b, cwd=wt)
        self.git("commit", "-q", "--allow-empty", "-m", "external a")
        a_head = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "--force", "origin", "%s:topic" % a_head)
        self.routes({}, head=a_head)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertIn("head_moved", [e["kind"] for e in out["events"]])
        self.adopt_head(wt)
        self.git("reset", "-q", "--hard", a_head, cwd=wt)
        self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        st = self.cli("status")
        self.assertEqual((st["previous_heads"], st["adopted_heads"]), ([], [b, a_head]))
        # The PR returns to B: delivered once as a fresh decision, and B leaves
        # adopted_heads before the delivery.
        self.git("push", "-q", "--force", "origin", "%s:topic" % b)
        self.routes({}, head=b)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertEqual([(e["kind"], e["head"]) for e in out["events"]], [("head_moved", b)])
        self.assertEqual(self.cli("status")["adopted_heads"], [a_head])
        self.cli("ack", "head:" + b, cwd=wt)
        for _ in range(2):
            out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
            self.assertEqual(out["outcome"], "continue")
            self.assertNotIn("events", out)
            st = self.cli("status")
            self.assertIn("head:" + b, st["acked"])
            self.assertEqual(st["inbox"], {})

    def test_unacked_adopted_head_replayed_by_a_lagging_api_is_not_retired(self):
        # The session adopts B without the worker acknowledging B's move, then adopts A,
        # and a poll at A closes the lag window. The PR view then replays B while the
        # branch ref still sits at A: lag. No decision may be delivered and B's adoption
        # record must stay — otherwise the worker's ack of that stale decision would
        # suppress the genuine return to B the record exists to catch.
        self.cli("start")
        wt = self.worker()
        self.git("commit", "-q", "--allow-empty", "-m", "external b")
        b = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "origin", "topic")
        self.routes({}, head=b)
        self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.adopt_head(wt)
        self.git("reset", "-q", "--hard", b, cwd=wt)
        self.git("commit", "-q", "--allow-empty", "-m", "external a")
        a_head = self.git("rev-parse", "HEAD")
        self.git("push", "-q", "--force", "origin", "%s:topic" % a_head)
        self.routes({}, head=a_head)
        self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.adopt_head(wt)
        self.git("reset", "-q", "--hard", a_head, cwd=wt)
        self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        st = self.cli("status")
        self.assertEqual((st["previous_heads"], st["adopted_heads"]), ([], [b, a_head]))
        self.assertNotIn("head:" + b, st["surfaced"])
        # Lag replay: the PR view reports B, the branch ref is still at A.
        self.routes({}, head=b)
        for _ in range(2):
            out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
            self.assertEqual(out["outcome"], "continue")
            self.assertNotIn("events", out)
            st = self.cli("status")
            self.assertEqual(st["adopted_heads"], [b, a_head])
            self.assertNotIn("head:" + b, st["surfaced"])
            self.assertEqual(st["inbox"], {})
        # The genuine return: the branch ref confirms B. Delivered once, fresh, and B's
        # record is retired only now.
        self.git("push", "-q", "--force", "origin", "%s:topic" % b)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertEqual(out["outcome"], "action_needed")
        self.assertEqual([(e["kind"], e["head"]) for e in out["events"]], [("head_moved", b)])
        self.assertEqual(self.cli("status")["adopted_heads"], [a_head])
        self.cli("ack", "head:" + b, cwd=wt)
        out = self.cli("wait", "--immediate", "--max-wait", "0", cwd=wt)
        self.assertEqual(out["outcome"], "continue")
        self.assertIn("head:" + b, self.cli("status")["acked"])

    def test_bits_trigger_rechecks_the_head_before_posting(self):
        self.cli("start")
        self.routes(self.bits_routes())
        self.cli("wait", "--immediate", "--max-wait", "0")
        self.assertIn("bits:" + self.head, self.cli("status")["inbox"])
        mod = self.load_cli()
        pr_reads = []
        real = mod.gh_api
        moved = "b" * 40

        def gh(path, *args, **kw):
            res = real(path, *args, **kw)
            if path == "repos/o/r/pulls/1":
                pr_reads.append(res["head"]["sha"])
                if len(pr_reads) == 2:
                    res = dict(res, head=dict(res["head"], sha=moved))
            return res

        with unittest.mock.patch.object(mod, "gh_api", gh), \
                contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(mod.main(["trigger-bits", "--pr", "1", "--head", self.head,
                                       "--reason", "all-refuted"]), 0)
        self.assertEqual(json.loads(out.getvalue())["result"], "head_moved")
        self.assertFalse([c for c in self.calls() if c["key"] == "POST repos/o/r/issues/1/comments"
                          and c["body"].get("body") == P.BITS_TRIGGER])

    def test_replaced_worker_is_refused(self):
        self.cli("start")
        wt = os.path.join(self.tmp, "wt")
        self.cli("worktree", "--head", self.head, "--dir", wt)
        # A replacement launch rebinds the run to its own worktree.
        self.edit_state(worker_dir="/gone/worktree")
        out = self.cli("ack", "whatever", cwd=wt, rc=1)
        self.assertIn("not the run's current worker worktree", out["reason"])
        # The session checkout is equally refused for worker-owned work.
        self.assertIn("not the run's current worker worktree",
                      self.cli("ack", "whatever", rc=1)["reason"])

    def test_wait_lock_acquisition_respects_the_budget(self):
        self.cli("start")
        mod = self.load_cli()
        lock_path = os.path.join(self.repo, ".git", "babysit-pr", "pr-1.lock")
        with open(lock_path, "w") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            mod._budget_end = time.time() + 0.5
            a = types.SimpleNamespace(pr=1, immediate=False, max_wait=8)
            started = time.time()
            with contextlib.redirect_stdout(io.StringIO()):
                with self.assertRaises(mod.OutOfTime):
                    mod.wait_loop(a, time.time() + 60)
            self.assertLess(time.time() - started, 30)
            fcntl.flock(lock, fcntl.LOCK_UN)

    def test_apply_runs_from_a_subdirectory(self):
        self.cli("start")
        self.stage_fix(self.worker())
        out = self.cli("apply-handoff", cwd=os.path.join(self.repo, "ddprof-lib/src/main/cpp"))
        self.assertEqual(out["result"], "committed")

    def test_mnemonic_prefix_config_keeps_the_handoff_byte_exact(self):
        self.git("config", "diff.mnemonicPrefix", "true")
        self.cli("start")
        self.stage_fix(self.worker())
        self.cli("apply-handoff")
        self.write_marker()
        out = self.cli("push-and-reply")
        self.assertEqual(out["result"], "pushed")

    def test_status_reports_the_verified_base_ref(self):
        self.cli("start")
        st = self.cli("status")
        self.assertEqual((st["remote"], st["base"]), ("origin", "main"))

    def test_trigger_bits_refuses_a_non_bits_base(self):
        self.cli("start")
        self.routes(self.bits_routes(), base_ref="release/1.2")
        # Seeded directly: a wait on this base surfaces no bits_red event at all.
        self.edit_state(inbox={"bits:" + self.head: {"kind": "bits_red", "key": "bits:" + self.head,
                                                     "source": "bits:" + self.head}})
        out = self.cli("trigger-bits", "--head", self.head, "--reason", "all-refuted", rc=1)
        self.assertIn("Bits reviews only", out["reason"])


if __name__ == "__main__":
    unittest.main()
