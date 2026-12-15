#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for .github/scripts/check_human_review_labels.py.
# Run with: .github/scripts/tests/test_check_human_review_labels.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
CHECK="$SCRIPT_DIR/../check_human_review_labels.py"
TESTS=0
FAILED=0

# expect <name> <expected-exit> <PR_LABELS-json> [expected-stderr-substring]
expect() {
  local name=$1 want=$2 labels=$3 want_err=${4:-}
  local rc=0 stderr=""
  stderr=$(env -u PR_WAIVER_EVENTS PR_LABELS="$labels" python3 "$CHECK" 2>&1 >/dev/null) || rc=$?
  TESTS=$((TESTS + 1))
  if [ "$rc" -ne "$want" ]; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: exit $rc, want $want (stderr: $stderr)" >&2
    return
  fi
  if [ -n "$want_err" ] && [[ "$stderr" != *"$want_err"* ]]; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: stderr '$stderr' does not contain '$want_err'" >&2
  fi
}

# expect_events <name> <expected-exit> <labels> <waiver-events-json> [err]
expect_events() {
  local name=$1 want=$2 labels=$3 events=$4 want_err=${5:-}
  local rc=0 stderr=""
  stderr=$(
    PR_LABELS="$labels" \
    PR_WAIVER_EVENTS="$events" \
    python3 "$CHECK" 2>&1 >/dev/null
  ) || rc=$?
  TESTS=$((TESTS + 1))
  if [ "$rc" -ne "$want" ]; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: exit $rc, want $want (stderr: $stderr)" >&2
    return
  fi
  if [ -n "$want_err" ] && [[ "$stderr" != *"$want_err"* ]]; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: stderr '$stderr' does not contain '$want_err'" >&2
  fi
}

HUMAN_EVENT='[{"actor": "jbachorik", "actor_type": "User"}]'

# Valid combinations
expect "no labels" 0 '[]'
expect "unrelated labels only" 0 '["bug", "test:asan"]'
expect "mandatory alone" 0 '["human_review:mandatory"]'
expect "recommended alone" 0 '["human_review:recommended"]'
expect "author alone" 0 '["human_review:author"]'
expect_events "recommended + waived by human" 0 \
  '["human_review:recommended", "human_review:waived"]' "$HUMAN_EVENT"
expect_events "recommended + waived + unrelated" 0 \
  '["test:release", "human_review:recommended", "human_review:waived"]' "$HUMAN_EVENT"
expect_events "case-insensitive valid" 0 \
  '["Human_Review:Recommended", "Human_Review:Waived"]' "$HUMAN_EVENT"

# Invalid waiver combinations
expect_events "waiving mandatory is blocked" 1 \
  '["human_review:mandatory", "human_review:waived"]' "$HUMAN_EVENT" \
  "human_review:mandatory cannot be waived"
expect_events "waiving mandatory case-insensitive" 1 \
  '["Human_Review:Mandatory", "HUMAN_REVIEW:WAIVED"]' "$HUMAN_EVENT" \
  "human_review:mandatory cannot be waived"
expect_events "waiving author is blocked" 1 \
  '["human_review:author", "human_review:waived"]' "$HUMAN_EVENT" \
  "human_review:waived requires human_review:recommended"
expect_events "waived alone is blocked" 1 \
  '["human_review:waived"]' "$HUMAN_EVENT" \
  "human_review:waived requires human_review:recommended"

# Mutually exclusive assessment labels (exact boundary: 2 rejected)
expect "mandatory + recommended" 1 '["human_review:mandatory", "human_review:recommended"]' \
  "multiple human_review assessment labels"
expect "mandatory + author" 1 '["human_review:mandatory", "human_review:author"]' \
  "multiple human_review assessment labels"
expect "recommended + author" 1 '["human_review:recommended", "human_review:author"]' \
  "multiple human_review assessment labels"
expect "all three assessments" 1 '["human_review:mandatory", "human_review:recommended", "human_review:author"]' \
  "multiple human_review assessment labels"
expect_events "mandatory + recommended + waived reports mandatory block" 1 \
  '["human_review:mandatory", "human_review:recommended", "human_review:waived"]' "$HUMAN_EVENT" \
  "human_review:mandatory cannot be waived"

# Persistent waiver actor verification (fail closed when provenance is missing/unverified)
expect "unset PR_WAIVER_EVENTS with active waiver fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  "PR_WAIVER_EVENTS is missing or empty"
expect_events "human re-applies after earlier bot waiver passes" 0 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "dependabot[bot]", "actor_type": "Bot"}, {"actor": "jbachorik", "actor_type": "User"}]'
expect_events "bot latest waiver fails even after earlier human waiver" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "jbachorik", "actor_type": "User"}, {"actor": "datadog-bot", "actor_type": "Bot"}]' \
  "human_review:waived may only be applied by a human User, not datadog-bot (Bot)"
expect_events "bot suffix login fails regardless of actor_type" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "dependabot[bot]", "actor_type": "User"}]' \
  "human_review:waived may only be applied by a human User, not dependabot[bot] (User)"
expect_events "unknown empty actor_type fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "automation", "actor_type": ""}]' \
  "not automation (unknown type)"
expect_events "non-User actor_type fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "datadog", "actor_type": "Organization"}]' \
  "not datadog (Organization)"
expect_events "empty actor string reports <unknown>" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "", "actor_type": "Bot"}]' \
  "not <unknown> (Bot)"
expect_events "non-string actor fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": 123, "actor_type": "User"}]' \
  "must have string actor and actor_type fields"
expect_events "non-string actor_type fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[{"actor": "jbachorik", "actor_type": null}]' \
  "must have string actor and actor_type fields"
expect_events "missing waiver event fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[]' \
  "no labeled event was found"
expect_events "malformed PR_WAIVER_EVENTS fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '[bad-json' \
  "not valid JSON"
expect_events "empty PR_WAIVER_EVENTS string fails closed" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  '' \
  "PR_WAIVER_EVENTS is missing or empty"
expect_events "no waiver label ignores PR_WAIVER_EVENTS" 0 \
  '["human_review:recommended"]' \
  '[]'

# Unknown human_review:* labels
expect "unknown human_review label" 1 '["human_review:optional"]' \
  "unknown human_review label(s): human_review:optional"
expect "unknown alongside valid" 1 '["human_review:author", "human_review:typo"]' \
  "unknown human_review label(s): human_review:typo"

# Malformed inputs
expect "empty PR_LABELS" 1 '' "missing or empty"
expect "invalid JSON" 1 '[not-json' "not valid JSON"
expect "JSON object instead of array" 1 '{"label": "human_review:author"}' "JSON array of strings"
expect "JSON array with non-string" 1 '[123]' "JSON array of strings"

# Unset PR_LABELS
TESTS=$((TESTS + 1))
rc=0
stderr=$(env -u PR_LABELS python3 "$CHECK" 2>&1 >/dev/null) || rc=$?
if [ "$rc" -ne 1 ] || [[ "$stderr" != *"missing or empty"* ]]; then
  FAILED=$((FAILED + 1))
  echo "FAIL: unset PR_LABELS: exit $rc, stderr '$stderr'" >&2
fi

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
