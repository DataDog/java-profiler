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
  stderr=$(PR_LABELS=$labels python3 "$CHECK" 2>&1 >/dev/null) || rc=$?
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

# expect_event <name> <expected-exit> <labels> <action> <label> <sender> <sender-type> [err]
expect_event() {
  local name=$1 want=$2 labels=$3 action=$4 label=$5 sender=$6 stype=$7 want_err=${8:-}
  local rc=0 stderr=""
  stderr=$(
    PR_LABELS=$labels \
    PR_EVENT_ACTION=$action \
    PR_EVENT_LABEL=$label \
    PR_EVENT_SENDER=$sender \
    PR_EVENT_SENDER_TYPE=$stype \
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

# Valid combinations
expect "no labels" 0 '[]'
expect "unrelated labels only" 0 '["bug", "test:asan"]'
expect "mandatory alone" 0 '["human_review:mandatory"]'
expect "recommended alone" 0 '["human_review:recommended"]'
expect "author alone" 0 '["human_review:author"]'
expect "recommended + waived" 0 '["human_review:recommended", "human_review:waived"]'
expect "recommended + waived + unrelated" 0 '["test:release", "human_review:recommended", "human_review:waived"]'
expect "case-insensitive valid" 0 '["Human_Review:Recommended", "Human_Review:Waived"]'

# Invalid waiver combinations
expect "waiving mandatory is blocked" 1 '["human_review:mandatory", "human_review:waived"]' \
  "human_review:mandatory cannot be waived"
expect "waiving mandatory case-insensitive" 1 '["Human_Review:Mandatory", "HUMAN_REVIEW:WAIVED"]' \
  "human_review:mandatory cannot be waived"
expect "waiving author is blocked" 1 '["human_review:author", "human_review:waived"]' \
  "human_review:waived requires human_review:recommended"
expect "waived alone is blocked" 1 '["human_review:waived"]' \
  "human_review:waived requires human_review:recommended"

# Mutually exclusive assessment labels
expect "mandatory + recommended" 1 '["human_review:mandatory", "human_review:recommended"]' \
  "multiple human_review assessment labels"
expect "mandatory + author" 1 '["human_review:mandatory", "human_review:author"]' \
  "multiple human_review assessment labels"
expect "recommended + author" 1 '["human_review:recommended", "human_review:author"]' \
  "multiple human_review assessment labels"
expect "all three assessments" 1 '["human_review:mandatory", "human_review:recommended", "human_review:author"]' \
  "multiple human_review assessment labels"
expect "mandatory + recommended + waived reports mandatory block" 1 \
  '["human_review:mandatory", "human_review:recommended", "human_review:waived"]' \
  "human_review:mandatory cannot be waived"

# Bot waiver actor checks
expect_event "human applies waived on recommended" 0 \
  '["human_review:recommended", "human_review:waived"]' \
  "labeled" "human_review:waived" "jbachorik" "User"
expect_event "bot sender type applies waived" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  "labeled" "human_review:waived" "datadog-bot" "Bot" \
  "human_review:waived may only be applied by a human"
expect_event "bot suffix login applies waived" 1 \
  '["human_review:recommended", "human_review:waived"]' \
  "labeled" "human_review:waived" "dependabot[bot]" "User" \
  "human_review:waived may only be applied by a human"
expect_event "bot applies waived case-insensitive" 1 \
  '["human_review:recommended", "Human_Review:Waived"]' \
  "labeled" "Human_Review:Waived" "github-actions[bot]" "Bot" \
  "human_review:waived may only be applied by a human"
expect_event "bot applies non-waived label is allowed" 0 \
  '["human_review:recommended"]' \
  "labeled" "human_review:recommended" "github-actions[bot]" "Bot"
expect_event "synchronize by bot with existing waiver is allowed" 0 \
  '["human_review:recommended", "human_review:waived"]' \
  "synchronize" "" "github-actions[bot]" "Bot"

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
