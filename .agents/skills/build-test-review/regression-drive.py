# Copyright 2026, Datadog, Inc.
"""Exercise and check review-stage evidence without issuing a review marker."""

import argparse
import json
from pathlib import Path
import re
import unittest


def reviewer(row, *, pi, docs_only, code_review, sphinx):
    """Apply reviewer availability to a row classified by the orchestrator."""
    if row not in {"trust", "fix", "production", "docs"}:
        raise ValueError(f"Unclassified scope: {row}")
    if row in {"trust", "production"} and sphinx:
        return "sphinx:standard"
    if code_review:
        return "code-review:high" if row == "trust" else "code-review:medium"
    if pi and sphinx and docs_only and row in {"fix", "docs"}:
        return "sphinx:standard"
    return None


def verify(events):
    """Check ordering and candidate identity; callers must authenticate live evidence."""
    stage, head, base = "preflight", None, None
    for event in events:
        kind = event["stage"]
        if kind != stage:
            raise ValueError(f"Expected {stage}, got {kind}")
        if kind == "preflight":
            if not event["delegation"] or not reviewer(**event["routing"]):
                stage = "handoff"
                continue
            stage = "implement"
        elif kind == "implement":
            base, head = event["base"], event["head"]
            if not all(re.fullmatch(r"[0-9a-f]{40}", sha) for sha in (base, head)) or base == head:
                raise ValueError("Implementation requires distinct full base and candidate SHAs")
            stage = "review"
        elif kind == "review":
            if (event["base"], event["head"]) != (base, head):
                raise ValueError("Review range does not match the candidate")
            expected = reviewer(**event["routing"])
            if expected is None or event["reviewer"] != expected:
                raise ValueError("Unexpected reviewer for committed scope")
            if event["state"] != "passed" or not event["report"]:
                raise ValueError("Review did not produce a passing report")
            stage = "test"
        elif kind == "test":
            if event["head"] != head or event["state"] != "passed":
                raise ValueError("Tests did not pass on the reviewed candidate")
            stage = "marker"
        elif kind == "marker":
            if event["head"] != head or event["writer"] != "parent":
                raise ValueError("Marker must come from the parent for the tested candidate")
            stage = "complete"
        else:
            raise ValueError(f"Unexpected event after {stage}")
    return stage


class FixtureTests(unittest.TestCase):
    def setUp(self):
        base, head = "1" * 40, "2" * 40
        routing = dict(row="docs", pi=True, docs_only=True, code_review=False, sphinx=True)
        self.events = [
            dict(stage="preflight", delegation=True, routing=routing),
            dict(stage="implement", base=base, head=head),
            dict(stage="review", base=base, head=head, routing=routing.copy(),
                 reviewer="sphinx:standard", state="passed", report="synthetic-report"),
            dict(stage="test", head=head, state="passed"),
            dict(stage="marker", head=head, writer="parent"),
        ]

    def test_routes(self):
        cases = [
            ("docs", True, True, True, True, "code-review:medium"),
            ("docs", True, True, False, True, "sphinx:standard"),
            ("fix", True, True, False, True, "sphinx:standard"),
            ("fix", True, False, False, True, None),
            ("docs", False, True, False, True, None),
            ("docs", True, False, False, True, None),
            ("trust", True, True, True, True, "sphinx:standard"),
            ("trust", True, False, True, False, "code-review:high"),
            ("production", True, False, True, True, "sphinx:standard"),
        ]
        for row, pi, docs_only, code_review, sphinx, expected in cases:
            with self.subTest(row=row, expected=expected):
                self.assertEqual(reviewer(row, pi=pi, docs_only=docs_only,
                                          code_review=code_review, sphinx=sphinx), expected)
        with self.assertRaisesRegex(ValueError, "Unclassified"):
            reviewer("unknown", pi=True, docs_only=True, code_review=False, sphinx=True)

    def test_stage_order(self):
        for length, next_stage in enumerate(("preflight", "implement", "review", "test",
                                             "marker", "complete")):
            self.assertEqual(verify(self.events[:length]), next_stage)
        for skipped in range(4):
            with self.assertRaisesRegex(ValueError, "Expected"):
                verify(self.events[:skipped] + self.events[skipped + 1:])
        with self.assertRaisesRegex(ValueError, "Expected complete"):
            verify(self.events + [self.events[-1]])

    def test_handoff_before_implementation(self):
        for availability in ("reviewer", "delegation"):
            with self.subTest(availability=availability):
                preflight = dict(self.events[0], delegation=availability != "delegation")
                preflight["routing"] = dict(preflight["routing"],
                                            sphinx=availability != "reviewer")
                self.assertEqual(verify([preflight]), "handoff")
                with self.assertRaisesRegex(ValueError, "Expected handoff"):
                    verify([preflight] + self.events[1:])

    def test_rejected_evidence(self):
        cases = [
            (1, "head", "1" * 40, "distinct"),
            (1, "head", "2222222", "full"),
            (2, "head", "3" * 40, "range"),
            (2, "base", "3" * 40, "range"),
            (2, "reviewer", "code-review:medium", "Unexpected reviewer"),
            (2, "routing", dict(self.events[2]["routing"], sphinx=False), "Unexpected reviewer"),
            (2, "state", "failed", "passing report"),
            (2, "report", "", "passing report"),
            (3, "head", "3" * 40, "reviewed candidate"),
            (3, "state", "blocked", "reviewed candidate"),
            (4, "head", "3" * 40, "tested candidate"),
            (4, "writer", "child", "parent"),
        ]
        for index, field, value, error in cases:
            with self.subTest(stage=index, field=field, value=value):
                events = list(self.events)
                events[index] = dict(events[index], **{field: value})
                with self.assertRaisesRegex(ValueError, error):
                    verify(events)

    def test_revised_candidate_needs_new_test_evidence(self):
        head = "3" * 40
        revised = [dict(event, head=head) if 1 <= i <= 2 else event
                   for i, event in enumerate(self.events)]
        self.assertEqual(verify(revised[:3]), "test")
        with self.assertRaisesRegex(ValueError, "reviewed candidate"):
            verify(revised)
        revised[3] = dict(revised[3], head=head)
        self.assertEqual(verify(revised[:4]), "marker")
        with self.assertRaisesRegex(ValueError, "tested candidate"):
            verify(revised)
        revised[4] = dict(revised[4], head=head)
        self.assertEqual(verify(revised), "complete")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path, help="check an observed stage trace instead of running synthetic tests")
    args = parser.parse_args()
    if args.evidence is None:
        unittest.main(argv=[__file__], verbosity=2)
    try:
        print(f"Stage trace: {verify(json.loads(args.evidence.read_text(encoding='utf-8')))}")
    except (KeyError, TypeError, ValueError, OSError) as error:
        parser.exit(1, f"Invalid stage trace: {error}\n")


if __name__ == "__main__":
    main()
