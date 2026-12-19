# Copyright 2026, Datadog, Inc.
"""Exercise and check review-stage evidence without issuing a review marker."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

from workflow_checkout import TEST_PREFIX, full_sha

GUARD_DENIALS = ["gradle-wrapper", "fresh-review"]
REVIEWER_SKILL = Path(__file__).resolve().parent.parent / "pre-pr-review/SKILL.md"
# Digest of the reviewer table and its fallbacks that reviewer() models; a policy edit must update both.
REVIEWER_POLICY_SHA256 = "312bad71eaafaa8029209f98ed9d903386da7a416016ee2b94889d5e55418804"


def boolean(name, value):
    if type(value) is not bool:
        raise ValueError(f"{name} must be a JSON boolean")
    return value


def reference(value):
    return isinstance(value, str) and bool(value.strip())


def absolute_path(value):
    if not isinstance(value, str):
        return False
    path = Path(value)
    return path.is_absolute() and str(path) == value and ".." not in path.parts


def reviewer_policy_digest(text):
    lines = [line.strip() for line in text.splitlines()]
    try:
        start = lines.index("| The range changes | Reviewer |")
        end = next(i for i in range(start, len(lines)) if lines[i].startswith("Report only"))
    except (ValueError, StopIteration):
        raise ValueError(f"No reviewer table in {REVIEWER_SKILL}") from None
    return hashlib.sha256("\n".join(lines[start:end]).encode()).hexdigest()


def check_reviewer_policy(text):
    if reviewer_policy_digest(text) != REVIEWER_POLICY_SHA256:
        raise ValueError(f"The reviewer table in {REVIEWER_SKILL} changed; update reviewer() and REVIEWER_POLICY_SHA256")


def reviewer(row, *, pi, docs_only, code_review, sphinx):
    """Model the standard-effort routes in pre-pr-review's reviewer table."""
    for name, value in dict(pi=pi, docs_only=docs_only, code_review=code_review, sphinx=sphinx).items():
        boolean(name, value)
    if row not in {"trust", "fix", "production", "docs"}:
        raise ValueError(f"Unclassified scope: {row}")
    if (row == "docs" and not docs_only) or (row == "production" and docs_only):
        raise ValueError(f"Inconsistent docs_only classification for {row}")
    if row in {"trust", "production"} and sphinx:
        return "sphinx:standard"
    if code_review:
        return "code-review:high" if row == "trust" else "code-review:medium"
    if pi and sphinx and docs_only and row in {"fix", "docs"}:
        return "sphinx:standard"
    return None


def verify(events):
    """Check order and reported identities; callers must authenticate live evidence."""
    if not isinstance(events, list):
        raise ValueError("Expected a JSON array of stage events")
    stage = "preflight"
    for event in events:
        kind = event["stage"]
        if kind != stage:
            raise ValueError(f"Expected {stage}, got {kind}")
        if kind == "preflight":
            worktree, branch, policy = event["worktree"], event["branch"], event["policy"]
            if not absolute_path(worktree) or not reference(branch) or not full_sha(policy):
                raise ValueError("Preflight requires the worktree, branch and trusted policy SHA")
            available = {
                "delegation": boolean("delegation", event["delegation"]),
                "startup": boolean("startup_verified", event["startup_verified"]),
                "s3-isolation": boolean("isolation_ready", event["isolation_ready"]),
                "reviewer": reviewer(**event["routing"]) is not None,
            }
            missing = sorted(reason for reason, present in available.items() if not present)
            stage = "handoff" if missing else "implement"
        elif kind == "handoff":
            if event["missing"] != missing:
                raise ValueError(f"Handoff must name missing prerequisites: {missing}")
            stage = "blocked"
        elif kind == "implement":
            base, head, merge_base = event["base"], event["head"], event["merge_base"]
            if not all(full_sha(sha) for sha in (base, head, merge_base)) or head in (base, merge_base):
                raise ValueError("Base and merge base must be full SHAs distinct from the candidate SHA")
            stage = "review"
        elif kind == "review":
            if (event["base"], event["head"]) != (base, head):
                raise ValueError("Review range does not match the candidate")
            expected = reviewer(**event["routing"])
            if expected is None or event["reviewer"] != expected:
                raise ValueError("Unexpected reviewer for committed scope")
            if event["state"] != "passed" or not reference(event["report"]):
                raise ValueError("Review did not produce a passing report reference")
            stage = "test"
        elif kind == "test":
            if event["head"] != head or event["state"] != "passed":
                raise ValueError("Tests did not pass on the reviewed candidate")
            clone, cwd = event["clone"], event["cwd"]
            if not absolute_path(clone) or clone == worktree or cwd != clone or event["policy"] != policy:
                raise ValueError("Tests must run in the distinct clone with the pinned policy SHA")
            if (Path(clone).name != "repo" or not Path(clone).parent.name.startswith(TEST_PREFIX)
                    or clone != event["issued_clone"] or not reference(event["issued_id"])
                    or event["clone_id"] != event["issued_id"]):
                raise ValueError("Tests must use the parent-issued S3 clone and ID")
            if not event["clone_id"].endswith(f":{head}:{policy}"):
                raise ValueError("The S3 clone ID must name the tested candidate and pinned policy")
            if event["denials"] != GUARD_DENIALS:
                raise ValueError(f"Tests must record both project-guard denials: {GUARD_DENIALS}")
            if (not boolean("mcp_isolated", event["mcp_isolated"])
                    or not reference(event["isolation"]) or not reference(event["session"])):
                raise ValueError("Tests need session-specific MCP isolation evidence")
            stage = "marker"
        elif kind == "marker":
            if event["head"] != head or event["writer"] != "parent":
                raise ValueError("Marker must come from the parent for the tested candidate")
            if (event["worktree"], event["branch"], event["merge_base"], event["policy"]) != (
                    worktree, branch, merge_base, policy):
                raise ValueError("Marker must bind the candidate worktree, branch, reviewed merge base and policy")
            stage = "complete"
        else:
            raise ValueError(f"Unexpected event after {stage}")
        if kind in {"implement", "review", "test"} and not boolean("unmarked", event["unmarked"]):
            raise ValueError(f"The candidate must still be unmarked after {kind}")
    return {"handoff": "awaiting handoff", "blocked": "handoff"}.get(stage, stage)


class StageTraceTests(unittest.TestCase):
    def setUp(self):
        base, head, policy = "1" * 40, "2" * 40, "3" * 40
        routing = dict(row="docs", pi=True, docs_only=True, code_review=False, sphinx=True)
        worktree, branch = "/fixture/worktree", "workflow-fixture"
        clone, clone_id = "/tmp/workflow-test-example/repo", f"1:2:1:3:{head}:{policy}"
        self.events = [
            dict(stage="preflight", delegation=True, startup_verified=True, isolation_ready=True,
                 routing=routing, worktree=worktree, branch=branch, policy=policy),
            dict(stage="implement", base=base, head=head, merge_base=base, unmarked=True),
            dict(stage="review", base=base, head=head, routing=routing.copy(),
                 reviewer="sphinx:standard", state="passed", report="synthetic-report", unmarked=True),
            dict(stage="test", head=head, state="passed", clone=clone, cwd=clone, policy=policy,
                 issued_clone=clone, issued_id=clone_id, clone_id=clone_id, denials=list(GUARD_DENIALS),
                 mcp_isolated=True, isolation="synthetic-isolation", session="synthetic-session", unmarked=True),
            dict(stage="marker", head=head, writer="parent", worktree=worktree, branch=branch, merge_base=base,
                 policy=policy),
        ]

    def test_routes(self):
        cases = [
            ("docs", True, True, True, True, "code-review:medium"),
            ("docs", True, True, False, True, "sphinx:standard"),
            ("docs", True, True, False, False, None),
            ("fix", True, True, False, True, "sphinx:standard"),
            ("fix", True, False, False, True, None),
            ("docs", False, True, False, True, None),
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
        for row, docs_only in (("docs", False), ("production", True)):
            with self.subTest(row=row), self.assertRaisesRegex(ValueError, "Inconsistent"):
                reviewer(row, pi=True, docs_only=docs_only, code_review=True, sphinx=True)

    def test_reviewer_model_matches_the_skill_table(self):
        text = REVIEWER_SKILL.read_text(encoding="utf-8")
        check_reviewer_policy(text)
        edited = text.replace("| Only docs, skills or tests | `/code-review` medium;", "| Only docs | `/code-review` medium;")
        self.assertNotEqual(edited, text)
        with self.assertRaisesRegex(ValueError, "update reviewer"):
            check_reviewer_policy(edited)
        with self.assertRaisesRegex(ValueError, "No reviewer table"):
            check_reviewer_policy(text.replace("| The range changes | Reviewer |", ""))
        with tempfile.TemporaryDirectory() as tmp:
            skills = Path(tmp) / "skills"
            drive = skills / "build-test-review"
            drive.mkdir(parents=True)
            for name in (Path(__file__).name, "workflow_checkout.py"):
                shutil.copy(Path(__file__).with_name(name), drive)
            (skills / "pre-pr-review").mkdir()
            (skills / "pre-pr-review/SKILL.md").write_text(edited, encoding="utf-8")
            trace = Path(tmp) / "trace.json"
            trace.write_text(json.dumps(self.events), encoding="utf-8")
            run = subprocess.run([sys.executable, "-B", str(drive / Path(__file__).name), "--evidence", str(trace)],
                                 capture_output=True, text=True)
            self.assertEqual(run.returncode, 1, run.stderr)
            self.assertIn("update reviewer() and REVIEWER_POLICY_SHA256", run.stderr)

    def test_trusted_copy_without_reviewer_table_names_it(self):
        with tempfile.TemporaryDirectory() as tmp:
            drive = Path(tmp) / "skills/build-test-review"
            drive.mkdir(parents=True)
            for name in (Path(__file__).name, "workflow_checkout.py"):
                shutil.copy(Path(__file__).with_name(name), drive)
            trace = Path(tmp) / "trace.json"
            trace.write_text(json.dumps(self.events), encoding="utf-8")
            run = subprocess.run([sys.executable, "-B", str(drive / Path(__file__).name), "--evidence", str(trace)],
                                 capture_output=True, text=True)
            self.assertEqual(run.returncode, 1, run.stderr)
            self.assertIn(f"Missing reviewer table {drive.parent / 'pre-pr-review/SKILL.md'}", run.stderr)
            self.assertIn("pre-pr-review/ beside build-test-review/", run.stderr)
            self.assertNotIn("Stage trace", run.stdout + run.stderr)

    def test_stage_order(self):
        for length, next_stage in enumerate(("preflight", "implement", "review", "test", "marker", "complete")):
            self.assertEqual(verify(self.events[:length]), next_stage)
        for skipped in range(4):
            with self.assertRaisesRegex(ValueError, "Expected"):
                verify(self.events[:skipped] + self.events[skipped + 1:])
        with self.assertRaisesRegex(ValueError, "Expected complete"):
            verify(self.events + [self.events[-1]])

    def test_handoff_names_missing_prerequisites_and_stops(self):
        for reason, flag in (("delegation", "delegation"), ("startup", "startup_verified"),
                             ("s3-isolation", "isolation_ready"), ("reviewer", None)):
            with self.subTest(reason=reason):
                preflight = self.events[0].copy()
                if flag:
                    preflight[flag] = False
                else:
                    preflight["routing"] = dict(preflight["routing"], sphinx=False)
                handoff = dict(stage="handoff", missing=[reason])
                self.assertEqual(verify([preflight]), "awaiting handoff")
                self.assertEqual(verify([preflight, handoff]), "handoff")
                with self.assertRaisesRegex(ValueError, "must name missing prerequisites"):
                    verify([preflight, dict(handoff, missing=[])])
                with self.assertRaisesRegex(ValueError, "Expected handoff"):
                    verify([preflight] + self.events[1:])
                with self.assertRaisesRegex(ValueError, "Expected blocked"):
                    verify([preflight, handoff] + self.events[1:])

    def test_strict_boolean_fields(self):
        for field in ("pi", "docs_only", "code_review", "sphinx"):
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, field):
                reviewer(**dict(self.events[0]["routing"], **{field: "false"}))
        for index, field in ((0, "delegation"), (0, "startup_verified"), (0, "isolation_ready"),
                             (1, "unmarked"), (3, "mcp_isolated")):
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, field):
                events = list(self.events)
                events[index] = dict(events[index], **{field: "false"})
                verify(events)

    def test_rejected_evidence(self):
        cases = [
            (0, "worktree", "relative/path", "Preflight"),
            (0, "worktree", "/fixture/../worktree", "Preflight"),
            (0, "branch", "", "Preflight"),
            (0, "policy", "stale", "Preflight"),
            (1, "head", "1" * 40, "distinct"),
            (1, "head", "2222222", "full"),
            (1, "unmarked", False, "unmarked after implement"),
            (2, "head", "4" * 40, "range"),
            (2, "base", "4" * 40, "range"),
            (2, "reviewer", "code-review:medium", "Unexpected reviewer"),
            (2, "routing", dict(self.events[2]["routing"], sphinx=False), "Unexpected reviewer"),
            (2, "state", "failed", "passing report"),
            (2, "report", " ", "passing report"),
            (2, "report", 1, "passing report"),
            (2, "unmarked", False, "unmarked after review"),
            (3, "head", "4" * 40, "reviewed candidate"),
            (3, "state", "blocked", "reviewed candidate"),
            (3, "clone", "fixture/test", "distinct clone"),
            (3, "cwd", self.events[0]["worktree"], "distinct clone"),
            (3, "policy", "4" * 40, "pinned policy"),
            (3, "issued_clone", "/tmp/workflow-test-other/repo", "parent-issued"),
            (3, "issued_id", "", "parent-issued"),
            (3, "clone_id", "other-id", "parent-issued"),
            (3, "denials", ["gradle-wrapper"], "both project-guard denials"),
            (3, "denials", [], "both project-guard denials"),
            (3, "mcp_isolated", False, "isolation evidence"),
            (3, "isolation", "", "isolation evidence"),
            (3, "session", "", "isolation evidence"),
            (3, "unmarked", False, "unmarked after test"),
            (4, "head", "4" * 40, "tested candidate"),
            (4, "writer", "child", "parent"),
            (4, "branch", "not-the-fixture", "worktree, branch"),
            (4, "worktree", "/fixture/parent", "worktree, branch"),
            (4, "merge_base", "4" * 40, "reviewed merge base"),
            (4, "policy", "4" * 40, "and policy"),
        ]
        for index, field, value, error in cases:
            with self.subTest(stage=index, field=field, value=value):
                events = list(self.events)
                events[index] = dict(events[index], **{field: value})
                with self.assertRaisesRegex(ValueError, error):
                    verify(events)
        worktree = self.events[0]["worktree"]
        events = list(self.events)
        events[3] = dict(events[3], clone=worktree, cwd=worktree)
        with self.assertRaisesRegex(ValueError, "distinct clone"):
            verify(events)
        stale = f"1:2:1:3:{'4' * 40}:{self.events[0]['policy']}"
        events[3] = dict(self.events[3], issued_id=stale, clone_id=stale)
        with self.assertRaisesRegex(ValueError, "tested candidate and pinned policy"):
            verify(events)
        stale = f"1:2:1:3:{self.events[3]['head']}:{'4' * 40}"
        events[3] = dict(self.events[3], issued_id=stale, clone_id=stale)
        with self.assertRaisesRegex(ValueError, "tested candidate and pinned policy"):
            verify(events)
        fixture = "/tmp/workflow-fixture-example/repo"
        events[3] = dict(self.events[3], clone=fixture, cwd=fixture, issued_clone=fixture)
        with self.assertRaisesRegex(ValueError, "parent-issued"):
            verify(events)

    def test_revised_candidate_needs_new_test_evidence(self):
        head = "4" * 40
        revised = [dict(event, head=head) if 1 <= i <= 2 else event
                   for i, event in enumerate(self.events)]
        self.assertEqual(verify(revised[:3]), "test")
        with self.assertRaisesRegex(ValueError, "reviewed candidate"):
            verify(revised)
        revised_id = f"1:2:1:3:{head}:{revised[0]['policy']}"
        revised[3] = dict(revised[3], head=head, issued_id=revised_id, clone_id=revised_id)
        self.assertEqual(verify(revised[:4]), "marker")
        with self.assertRaisesRegex(ValueError, "tested candidate"):
            verify(revised)
        revised[4] = dict(revised[4], head=head)
        self.assertEqual(verify(revised), "complete")

    def test_evidence_exit_status(self):
        preflight = dict(self.events[0], isolation_ready=False)
        with tempfile.TemporaryDirectory() as tmp:
            trace = Path(tmp) / "trace.json"
            for events, code, output in (
                ({}, 1, "Invalid stage trace"),
                ([], 1, "Incomplete stage trace: preflight"),
                (self.events[:-1], 1, "Incomplete stage trace: marker"),
                ([preflight], 1, "Incomplete stage trace: awaiting handoff"),
                ([preflight, dict(stage="handoff", missing=["s3-isolation"])], 2, "Stage trace: handoff"),
                (self.events, 0, "Stage trace: complete"),
            ):
                with self.subTest(code=code, output=output):
                    trace.write_text(json.dumps(events), encoding="utf-8")
                    run = subprocess.run([sys.executable, "-B", __file__, "--evidence", str(trace)],
                                         capture_output=True, text=True)
                    self.assertEqual(run.returncode, code, run.stderr)
                    self.assertIn(output, run.stdout + run.stderr)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path,
                        help="check an observed stage trace instead of running synthetic tests")
    args = parser.parse_args()
    if args.evidence is None:
        unittest.main(argv=[__file__], verbosity=2)
    if not REVIEWER_SKILL.is_file():
        parser.exit(1, f"Missing reviewer table {REVIEWER_SKILL}: the trusted copy must hold "
                       "pre-pr-review/ beside build-test-review/\n")
    try:
        check_reviewer_policy(REVIEWER_SKILL.read_text(encoding="utf-8"))
        result = verify(json.loads(args.evidence.read_text(encoding="utf-8")))
    except (KeyError, TypeError, ValueError, OSError) as error:
        parser.exit(1, f"Invalid stage trace: {error}\n")
    if result == "handoff":
        parser.exit(2, "Stage trace: handoff\n")
    if result != "complete":
        parser.exit(1, f"Incomplete stage trace: {result}\n")
    print("Stage trace: complete")


if __name__ == "__main__":
    main()
