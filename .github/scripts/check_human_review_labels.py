#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Validate human_review:* labels on a pull request.

Enforces the human-review label contract from doc/WorkTracking.md:
  - At most one assessment label: human_review:mandatory,
    human_review:recommended, or human_review:author.
  - human_review:waived is valid only alongside human_review:recommended.
    Waiving human_review:mandatory fails the check.
  - Whenever human_review:waived is present, PR_WAIVER_EVENTS must be supplied
    and its most recent labeled event must come from a verified human User
    actor (actor_type == "User", non-empty login not ending in [bot]).
  - Unknown human_review:* labels are rejected.

Reads PR_LABELS (JSON array of live label name strings) and PR_WAIVER_EVENTS
(JSON array of {actor, actor_type} objects for chronological
human_review:waived labeled events; required whenever human_review:waived is
present) from the environment, so workflow expressions never reach a shell.

Exit codes: 0 valid, 1 invalid labels, unauthorized/unverified waiver, or
malformed input.
"""

import json
import os
import sys

PREFIX = "human_review:"
MANDATORY = "human_review:mandatory"
RECOMMENDED = "human_review:recommended"
AUTHOR = "human_review:author"
WAIVED = "human_review:waived"
ASSESSMENT_LABELS = frozenset({MANDATORY, RECOMMENDED, AUTHOR})
KNOWN_LABELS = ASSESSMENT_LABELS | {WAIVED}


def validate(labels):
    """Return a list of error strings for the given iterable of label names."""
    hr_by_lower = {}
    for label in labels:
        lower = label.lower()
        if lower.startswith(PREFIX):
            hr_by_lower[lower] = label

    errors = []
    unknown = sorted(
        orig for lower, orig in hr_by_lower.items() if lower not in KNOWN_LABELS
    )
    if unknown:
        errors.append(
            "unknown human_review label(s): %s (allowed: %s)"
            % (", ".join(unknown), ", ".join(sorted(KNOWN_LABELS)))
        )

    assessments = sorted(lower for lower in hr_by_lower if lower in ASSESSMENT_LABELS)
    if len(assessments) > 1:
        errors.append(
            "multiple human_review assessment labels: %s (pick at most one)"
            % ", ".join(assessments)
        )

    if WAIVED in hr_by_lower:
        if MANDATORY in hr_by_lower:
            errors.append(
                "%s cannot be waived; only %s may be waived"
                % (MANDATORY, RECOMMENDED)
            )
        elif RECOMMENDED not in hr_by_lower:
            errors.append(
                "%s requires %s; only recommended peer review may be waived"
                % (WAIVED, RECOMMENDED)
            )

    return errors


def validate_waiver_events(labels, raw_events):
    """Verify the latest human_review:waived labeled event came from a human User."""
    has_waived = any(label.lower() == WAIVED for label in labels)
    if not has_waived:
        return []
    if raw_events is None or not raw_events.strip():
        return ["PR_WAIVER_EVENTS is missing or empty while %s is present" % WAIVED]
    try:
        events = json.loads(raw_events)
    except json.JSONDecodeError as exc:
        return ["PR_WAIVER_EVENTS is not valid JSON: %s" % exc]
    if not isinstance(events, list) or not all(isinstance(e, dict) for e in events):
        return ["PR_WAIVER_EVENTS must be a JSON array of objects"]
    if not events:
        return [
            "%s is present but no labeled event was found to verify a human applied it"
            % WAIVED
        ]

    latest = events[-1]
    actor = latest.get("actor")
    actor_type = latest.get("actor_type")
    if not isinstance(actor, str) or not isinstance(actor_type, str):
        return ["PR_WAIVER_EVENTS entries must have string actor and actor_type fields"]
    login = actor.strip()
    atype = actor_type.strip()
    if atype.lower() != "user" or not login or login.lower().endswith("[bot]"):
        return [
            "%s may only be applied by a human User, not %s (%s)"
            % (WAIVED, login or "<unknown>", atype or "unknown type")
        ]
    return []


def main():
    raw = os.environ.get("PR_LABELS")
    if raw is None or not raw.strip():
        print("error: PR_LABELS environment variable is missing or empty", file=sys.stderr)
        return 1
    try:
        parsed = json.loads(raw)
    except json.JSONDecodeError as exc:
        print("error: PR_LABELS is not valid JSON: %s" % exc, file=sys.stderr)
        return 1
    if not isinstance(parsed, list) or not all(isinstance(x, str) for x in parsed):
        print("error: PR_LABELS must be a JSON array of strings", file=sys.stderr)
        return 1

    errors = validate(parsed)
    errors.extend(validate_waiver_events(parsed, os.environ.get("PR_WAIVER_EVENTS")))
    if errors:
        for err in errors:
            print("error: %s" % err, file=sys.stderr)
        return 1

    hr = sorted(x for x in parsed if x.lower().startswith(PREFIX))
    print("human_review labels: %s" % (", ".join(hr) if hr else "none"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
