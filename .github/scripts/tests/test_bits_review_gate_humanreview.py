# Copyright 2026, Datadog, Inc.
"""Tests for the mandatory human review gate.

Hermetic through the shared fake transport: the label switch (absent
label passes, differently cased label still gates, malformed label
entries fail closed), the approval contract (roster login, not the PR
author, latest review APPROVED, bound to the evaluated head; a
non-roster approval, a self-approval and a superseded approval do not
count), the gated bases (main and release/**, an unlisted base is not a
member), the per-SHA decision (no PR, head moved, PR closed, label
changed during evaluation, withdrawn approval during revalidation, a PR
retargeted into or out of the scoped set mid-evaluation, all fail closed), the unreadable-roster split (labeled PR fails, unlabeled
passes) and status publishing (exact context, suppression of an
identical write, failed write exit code).
"""

import json
import os
import sys
import tempfile
import unittest
import unittest.mock

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import bits_review_gate as gate  # noqa: E402
import codeowner_review_gate as cogate  # noqa: E402
import human_review_gate as hrgate  # noqa: E402

import bits_review_gate_testlib as testlib  # noqa: E402
from test_bits_review_gate_api import FakeResponse  # noqa: E402,F401

REPO = "DataDog/java-profiler"
API = "https://api.example.test"
GRAPHQL = "https://api.example.test/graphql"
GITHUB_TOKEN = "gh-read-token"
STATUS_TOKEN = "status-write-token"
SHA = "1" * 40
PULLS_URL = "%s/repos/%s/pulls?state=open&per_page=100" % (API, REPO)
STATUSES_URL = "%s/repos/%s/commits/%s/statuses?per_page=100" % (API, REPO, SHA)
ROSTER_LOGINS = frozenset({"owner-a", "owner-b"})


def seed_roster(testcase, logins=ROSTER_LOGINS):
    """Write a roster temp file and point the gate at it for the test's
    lifetime: the production path reads the file named by ROSTER_PATH."""
    handle = tempfile.NamedTemporaryFile("w", suffix="roster", delete=False)
    handle.write("".join("%s\n" % login for login in sorted(logins)))
    handle.close()
    patcher = unittest.mock.patch.object(cogate, "ROSTER_PATH", handle.name)
    patcher.start()
    testcase.addCleanup(patcher.stop)
    testcase.addCleanup(os.unlink, handle.name)


def make_client(transport):
    return hrgate.HumanReviewClient(REPO, transport=transport, env={
        "GITHUB_API_URL": API, "GITHUB_GRAPHQL_URL": GRAPHQL,
        "GITHUB_TOKEN": GITHUB_TOKEN})


def pr(number, head_sha=None, base_ref="main", labels=(), **overrides):
    """An open pulls-list PR record carrying every field the gate reads;
    the label list is empty unless the test supplies names."""
    record = testlib.build_pr_record(number, sha=head_sha or SHA,
                                     base_ref=base_ref)
    record["user"] = {"login": "pr-author"}
    record["labels"] = None if labels is None else [
        {"name": name} for name in labels]
    record.update(overrides)
    return record


def review(login, state, submitted_at, review_id=1, commit_oid=SHA):
    """A raw GraphQL-shaped review node, bound to the evaluated head
    unless a test overrides the commit."""
    return testlib.build_review_node(
        databaseId=review_id, state=state, submittedAt=submitted_at,
        commit={"oid": commit_oid},
        author={"__typename": "User", "login": login, "databaseId": 7})


def reviews_page(nodes, has_next=False, cursor="cursor-1"):
    return {"data": {"repository": {"pullRequest": {"reviews": {
        "nodes": nodes,
        "pageInfo": {"hasNextPage": has_next, "endCursor": cursor}}}}}}


class LabelSwitchTest(unittest.TestCase):
    def test_absent_label_passes_without_reviews(self):
        # The transport serves no reviews call: an unlabeled PR must not
        # even read reviews.
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101)]),
            FakeResponse(200, pr(101)),
            FakeResponse(200, [pr(101)]),
        ])
        self.assertEqual(hrgate.evaluate_sha(SHA, make_client(transport))[1],
                         "success")

    def test_casing_variant_of_the_label_still_gates(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("Human_Review:MANDATORY",))]),
            FakeResponse(200, reviews_page([])),
            FakeResponse(200, pr(101, labels=("Human_Review:MANDATORY",))),
        ])
        kind, state, description, _ = hrgate.evaluate_sha(
            SHA, make_client(transport))
        self.assertEqual(state, "failure")
        self.assertIn(hrgate.LABEL, description)

    def test_malformed_label_entry_fails_closed(self):
        record = pr(101, labels=("human_review:mandatory",))
        record["labels"] = [{"no": "name"}]
        transport = testlib.FakeTransport([FakeResponse(200, [record])])
        kind, state, description, _ = hrgate.evaluate_sha(
            SHA, make_client(transport))
        self.assertEqual(state, "failure")
        self.assertIn("malformed", description)

    def test_labels_value_of_the_wrong_type_fails_closed(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=None)]),
        ])
        kind, state, description, _ = hrgate.evaluate_sha(
            SHA, make_client(transport))
        self.assertEqual(state, "failure")
        self.assertIn("labels", description)


class ApprovalContractTest(unittest.TestCase):
    def setUp(self):
        seed_roster(self)

    def evaluate(self, transport):
        return hrgate.evaluate_sha(SHA, make_client(transport))

    def labeled_pr_transport(self, review_nodes, fresh_review_nodes=None):
        return testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
            FakeResponse(200, reviews_page(review_nodes)),
            FakeResponse(200, pr(101, labels=("human_review:mandatory",))),
            FakeResponse(200, reviews_page(
                fresh_review_nodes
                if fresh_review_nodes is not None else review_nodes)),
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
        ])

    def test_roster_approval_on_the_head_passes(self):
        transport = self.labeled_pr_transport(
            [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")])
        self.assertEqual(self.evaluate(transport)[1], "success")

    def test_labeled_without_any_review_fails_with_target_url(self):
        transport = self.labeled_pr_transport([])
        kind, state, description, target_url = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("approval from @DataDog/profiling-java", description)
        self.assertIn(hrgate.LABEL, description)
        self.assertEqual(target_url, "https://github.com/%s/pull/101" % (REPO,))

    def test_non_roster_approval_does_not_count(self):
        transport = self.labeled_pr_transport(
            [review("outsider", "APPROVED", "2026-01-01T00:00:00Z")])
        self.assertEqual(self.evaluate(transport)[1], "failure")

    def test_self_approval_does_not_count(self):
        transport = self.labeled_pr_transport(
            [review("pr-author", "APPROVED", "2026-01-01T00:00:00Z")])
        self.assertEqual(self.evaluate(transport)[1], "failure")

    def test_superseded_approval_does_not_count(self):
        transport = self.labeled_pr_transport([
            review("owner-a", "APPROVED", "2026-01-01T00:00:00Z", 1),
            review("owner-a", "CHANGES_REQUESTED",
                   "2026-01-02T00:00:00Z", 2),
        ])
        self.assertEqual(self.evaluate(transport)[1], "failure")

    def test_approval_on_another_commit_does_not_count(self):
        transport = self.labeled_pr_transport(
            [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z",
                    commit_oid="2" * 40)])
        self.assertEqual(self.evaluate(transport)[1], "failure")

    def test_withdrawn_approval_during_evaluation_fails(self):
        # An approval dismissed between the first read and the revalidation
        # must not leave a success: the fresh reviews no longer hold one.
        transport = self.labeled_pr_transport(
            [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z", 1)],
            fresh_review_nodes=[
                review("owner-a", "DISMISSED", "2026-01-02T00:00:00Z", 2)])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn(hrgate.LABEL, description)


class GatedBaseTest(unittest.TestCase):
    def setUp(self):
        seed_roster(self)

    def evaluate(self, transport):
        return hrgate.evaluate_sha(SHA, make_client(transport))

    def test_release_base_pr_is_gated(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, base_ref="release/0.77._",
                                  labels=("human_review:mandatory",))]),
            FakeResponse(200, reviews_page(
                [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")])),
            FakeResponse(200, pr(101, base_ref="release/0.77._",
                                 labels=("human_review:mandatory",))),
            FakeResponse(200, reviews_page(
                [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")])),
            FakeResponse(200, [pr(101, base_ref="release/0.77._",
                                  labels=("human_review:mandatory",))]),
        ])
        self.assertEqual(self.evaluate(transport)[1], "success")

    def test_unlisted_base_is_not_a_member(self):
        # A PR the gate does not cover is invisible here: no member, no
        # write — the same empty outcome as no PR at the SHA.
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, base_ref="feature/experiment",
                                  labels=("human_review:mandatory",))]),
        ])
        self.assertEqual(self.evaluate(transport)[0], "empty")


class EvaluateShaFailClosedTest(unittest.TestCase):
    def setUp(self):
        seed_roster(self)

    def evaluate(self, transport):
        return hrgate.evaluate_sha(SHA, make_client(transport))

    def test_no_open_pr_at_sha_yields_empty(self):
        transport = testlib.FakeTransport([FakeResponse(200, [])])
        self.assertEqual(self.evaluate(transport)[0], "empty")

    def test_head_moved_after_reads_writes_nothing(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
            FakeResponse(200, reviews_page(
                [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")])),
            FakeResponse(200, pr(101, head_sha="3" * 40)),
        ])
        self.assertEqual(self.evaluate(transport)[0], "empty")

    def test_closed_pr_after_reads_writes_nothing(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
            FakeResponse(200, reviews_page(
                [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")])),
            FakeResponse(200, testlib.build_pr_record(101, sha=SHA,
                                                      state="closed")),
        ])
        self.assertEqual(self.evaluate(transport)[0], "empty")

    def test_label_added_during_evaluation_fails_closed(self):
        # The pass was decided while the label was absent; a label that
        # appears mid-read means the decision inputs are stale — fail and
        # let the next evaluation publish.
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101)]),
            FakeResponse(200, pr(101, labels=("human_review:mandatory",))),
        ])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("label changed", description)

    def test_label_removed_during_evaluation_fails_closed(self):
        # The pass was decided while the label was present; a label that
        # disappears mid-read means the decision inputs are stale — fail
        # and let the next evaluation publish.
        approved = [review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")]
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
            FakeResponse(200, reviews_page(approved)),
            FakeResponse(200, pr(101)),
        ])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("label changed", description)

    def test_unreadable_roster_fails_the_labeled_pr_only(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
        ])
        with unittest.mock.patch.object(
                cogate, "ROSTER_PATH", "no-such-roster-file"):
            kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("owner roster unreadable", description)

    def test_unreadable_roster_leaves_unlabeled_pr_passing(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101)]),
            FakeResponse(200, pr(101)),
            FakeResponse(200, [pr(101)]),
        ])
        with unittest.mock.patch.object(
                cogate, "ROSTER_PATH", "no-such-roster-file"):
            self.assertEqual(self.evaluate(transport)[1], "success")

    def test_labeled_pr_retargeted_into_scope_fails_closed(self):
        # An unlabeled main PR shares the SHA with a labeled feature-base
        # PR; the latter is retargeted to main after the first listing. The
        # per-member refresh never sees it, so only the re-listing of the
        # complete scoped set can keep the status from passing unreviewed.
        labeled = ("human_review:mandatory",)
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101),
                               pr(102, base_ref="feature/x", labels=labeled)]),
            FakeResponse(200, pr(101)),
            FakeResponse(200, [pr(101), pr(102, labels=labeled)]),
        ])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("PR set changed", description)

    def test_member_leaving_scope_during_evaluation_fails_closed(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101), pr(102)]),
            FakeResponse(200, pr(101)),
            FakeResponse(200, pr(102)),
            FakeResponse(200, [pr(101), pr(102, base_ref="feature/x")]),
        ])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("PR set changed", description)

    def test_relisting_failure_fails_closed(self):
        transport = testlib.FakeTransport(
            [FakeResponse(200, [pr(101)]), FakeResponse(200, pr(101))]
            + [FakeResponse(500, []) for _ in range(gate.MAX_ATTEMPTS)])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("pulls revalidation failed", description)

    def test_malformed_relisted_record_fails_closed(self):
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101)]),
            FakeResponse(200, pr(101)),
            FakeResponse(200, [pr(101), "not-a-record"]),
        ])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("malformed PR record", description)

    def test_malformed_relisted_base_fails_closed(self):
        # A relisted record without a usable base ref cannot be scoped:
        # skipping it would let a labeled PR escape the re-list check, so
        # the whole re-list fails.
        record = pr(101)
        record["base"] = {"no": "ref"}
        transport = testlib.FakeTransport([
            FakeResponse(200, [pr(101)]),
            FakeResponse(200, pr(101)),
            FakeResponse(200, [record]),
        ])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("malformed PR record", description)

    def test_pulls_read_failure_fails_closed(self):
        transport = testlib.FakeTransport(
            [FakeResponse(500, []) for _ in range(gate.MAX_ATTEMPTS)])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("pulls read failed", description)

    def test_malformed_head_sha_fails_closed(self):
        record = pr(101, labels=("human_review:mandatory",))
        record["head"] = {}
        transport = testlib.FakeTransport([FakeResponse(200, [record])])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("malformed PR record", description)

    def test_malformed_base_fails_closed(self):
        record = pr(101, labels=("human_review:mandatory",))
        record["base"] = {"no": "ref"}
        transport = testlib.FakeTransport([FakeResponse(200, [record])])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("malformed PR record", description)

    def test_review_read_failure_fails_closed(self):
        transport = testlib.FakeTransport(
            [FakeResponse(200, [pr(101, labels=("human_review:mandatory",))])]
            + [FakeResponse(500, []) for _ in range(gate.MAX_ATTEMPTS)])
        kind, state, description, _ = self.evaluate(transport)
        self.assertEqual(state, "failure")
        self.assertIn("cannot evaluate", description)


class PublishTest(unittest.TestCase):
    def setUp(self):
        seed_roster(self)

    def approved_transport(self, approved=True):
        review_nodes = []
        if approved:
            review_nodes = [
                review("owner-a", "APPROVED", "2026-01-01T00:00:00Z")]
        return testlib.FakeTransport([
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
            FakeResponse(200, reviews_page(review_nodes)),
            FakeResponse(200, pr(101, labels=("human_review:mandatory",))),
            FakeResponse(200, reviews_page(review_nodes)),
            FakeResponse(200, [pr(101, labels=("human_review:mandatory",))]),
            FakeResponse(200, []),  # read_statuses before the write
            FakeResponse(201, {}),  # the status POST itself
        ])

    def publish(self, transport):
        return hrgate.publish(SHA, make_client(transport), STATUS_TOKEN)

    def test_owner_review_publishes_success_and_exits_zero(self):
        transport = self.approved_transport()
        self.assertEqual(self.publish(transport), 0)
        self.assertTrue(
            any(call.full_url.endswith("/statuses/" + SHA)
                for call in transport.calls))
        payload = json.loads(transport.calls[-1].data)
        self.assertEqual(payload["context"], hrgate.STATUS_CONTEXT)
        self.assertEqual(payload["state"], "success")

    def test_missing_owner_review_publishes_failure_and_exits_one(self):
        transport = self.approved_transport(approved=False)
        self.assertEqual(self.publish(transport), 1)
        payload = json.loads(transport.calls[-1].data)
        self.assertEqual(payload["state"], "failure")
        self.assertIn(hrgate.LABEL, payload["description"])

    def test_identical_success_is_suppressed(self):
        transport = self.approved_transport()
        # Replace the empty read_statuses body with the status the flow is
        # about to write: identical, so the POST is suppressed.
        transport._responses[5] = FakeResponse(200, [{
            "id": 3, "state": "success",
            "context": hrgate.STATUS_CONTEXT,
            "description": "mandatory human review satisfied",
            "creator": {"login": gate.STATUS_CREATOR},
        }])
        self.assertEqual(self.publish(transport), 0)
        self.assertFalse(
            any(call.full_url.endswith("/statuses/" + SHA)
                for call in transport.calls))

    def test_no_pr_at_sha_writes_nothing(self):
        transport = testlib.FakeTransport([FakeResponse(200, [])])
        self.assertEqual(self.publish(transport), 0)
        self.assertFalse(
            any(call.full_url.endswith("/statuses/" + SHA)
                for call in transport.calls))

    def test_failed_write_exits_one(self):
        # The flow's final POST gets three 5xx: the status write exhausts
        # its attempts and fails.
        transport = self.approved_transport()
        transport._responses.pop()  # drop the successful POST response
        transport._responses.extend(
            [FakeResponse(500, []) for _ in range(gate.MAX_ATTEMPTS)])
        self.assertEqual(self.publish(transport), 1)


if __name__ == "__main__":
    unittest.main()
