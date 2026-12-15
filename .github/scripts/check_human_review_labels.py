#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Validate human_review:* labels on a pull request.

Enforces the human-review label contract from doc/WorkTracking.md:
  - At most one assessment label: human_review:mandatory,
    human_review:recommended, or human_review:author.
  - human_review:waived is valid only alongside human_review:recommended.
    Waiving human_review:mandatory fails the check.
  - Bot actors (*[bot] or sender type Bot) may not apply human_review:waived
    on labeled events.
  - Unknown human_review:* labels are rejected.

Reads PR_LABELS (JSON array of label name strings) and optional event actor
fields (PR_EVENT_ACTION, PR_EVENT_LABEL, PR_EVENT_SENDER, PR_EVENT_SENDER_TYPE)
from the environment, so workflow expressions never reach a shell.

Exit codes: 0 valid, 1 invalid labels, bot waiver, or malformed input.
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


def validate_waiver_actor(event_action, event_label, sender, sender_type):
    """Reject bot actors applying human_review:waived on labeled events."""
    if event_action.lower() != "labeled":
        return []
    if event_label.lower() != WAIVED:
        return []
    if sender_type.lower() == "bot" or sender.lower().endswith("[bot]"):
        actor = sender or "<unknown>"
        return [
            "%s may only be applied by a human, not bot actor %s"
            % (WAIVED, actor)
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
    errors.extend(
        validate_waiver_actor(
            os.environ.get("PR_EVENT_ACTION", ""),
            os.environ.get("PR_EVENT_LABEL", ""),
            os.environ.get("PR_EVENT_SENDER", ""),
            os.environ.get("PR_EVENT_SENDER_TYPE", ""),
        )
    )
    if errors:
        for err in errors:
            print("error: %s" % err, file=sys.stderr)
        return 1

    hr = sorted(x for x in parsed if x.lower().startswith(PREFIX))
    print("human_review labels: %s" % (", ".join(hr) if hr else "none"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
