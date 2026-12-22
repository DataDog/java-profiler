#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for .github/scripts/check_pr_conventions.py.
# Run with: .github/scripts/tests/test_check_pr_conventions.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
CHECK="$SCRIPT_DIR/../check_pr_conventions.py"
TESTS=0
FAILED=0
TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

# expect <name> <expected-exit> <body> <labels-json> <author> [extra-env...]
expect() {
  local name=$1 want=$2 body=$3 labels=$4 author=$5 rc=0
  shift 5
  env PR_BODY="$body" PR_LABELS="$labels" PR_AUTHOR="$author" "$@" \
    python3 "$CHECK" >/dev/null 2>"$TEMP_DIR/err" || rc=$?
  TESTS=$((TESTS + 1))
  if [ "$rc" -ne "$want" ]; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: exit $rc, want $want" >&2
    head -3 "$TEMP_DIR/err" | sed 's/^/    /' >&2
  fi
}

# expect_grep <name> <pattern> <body> <labels-json> <author> [extra-env...] — the run
# must exit 1 and its stderr must match the pattern. Output is captured before grepping:
# a piped `grep -q` closes the read end early and pipefail then reports the writer's
# SIGPIPE instead of grep's verdict.
expect_grep() {
  local name=$1 pattern=$2 body=$3 labels=$4 author=$5 out rc=0
  shift 5
  out=$(env PR_BODY="$body" PR_LABELS="$labels" PR_AUTHOR="$author" "$@" \
    python3 "$CHECK" 2>&1 >/dev/null) || rc=$?
  TESTS=$((TESTS + 1))
  if [ "$rc" -ne 1 ] || ! grep -q "$pattern" <<<"$out"; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: rc=$rc, stderr lacks '$pattern'" >&2
    head -3 <<<"$out" | sed 's/^/    /' >&2
  fi
}

# full <additional-notes-line> — the canonical valid body with the given Human review
# line (empty string leaves Additional Notes without an assessment).
full() {
  printf '**What does this PR do?**:\nDoes the thing.\n\n**Motivation**:\nBecause.\n\n**Additional Notes**:\n%s\n\n**How to test the change?**:\nTests pass.\n\n**For Datadog employees**:\n- [ ] If this PR touches code that signs or publishes.\n- [x] This PR doesn'\''t touch any of that.\n- [x] JIRA: PROF-7\n' "$1"
}

expect "valid body and matching label" 0 \
  "$(full '- **Human review:** Recommended (human_review:recommended). Touches native code.')" \
  '["human_review:recommended"]' alice

# --- required sections ---
drop_section() { # drop_section <heading> — drop the heading line and its section lines
  awk -v h="**$1**:" 'index($0, h) == 1 {skip=1; next} skip && /^\*\*.*\*\*:/ {skip=0} !skip'
}
for section in "What does this PR do?" "Motivation" "Additional Notes" \
               "How to test the change?" "For Datadog employees"; do
  expect "missing section: $section" 1 \
    "$(drop_section "$section" <<<"$(full '- **Human review:** Required. Signals.')")" \
    '["human_review:mandatory"]' alice
done
expect_grep "missing section names the section" "missing required PR template section" \
  "Only some text." '[]' alice
expect_grep "empty section says N/A is allowed" "empty PR template section" \
  "$(full '- **Human review:** not needed — none.' | sed 's/^Because.$//')" '[]' alice
expect_grep "placeholder JIRA-XXXX is rejected" "unfilled template placeholder" \
  "$(full '- **Human review:** not needed — none.' | sed 's/JIRA: PROF-7/JIRA: [JIRA-XXXX]/')" '[]' alice
expect "unchecked security checklist is rejected" 1 \
  "$(full '- **Human review:** not needed — none.' | sed "s/^- \[x\] This PR doesn't/- [ ] This PR doesn't/")" \
  '[]' alice
expect "security checklist with the none line deleted is rejected" 1 \
  "$(full '- **Human review:** not needed — none.' | grep -v 'doesn.t touch any of that')" \
  '[]' alice
expect_grep "placeholder on a template line is rejected" "unfilled template placeholder" \
  "$(full '- **Human review:** not needed — none.' | sed 's/^Tests pass.$/Run `- [ ] JIRA: [JIRA-XXXX]` first./')" \
  '[]' alice
expect "a prose placeholder mention is accepted" 0 \
  "$(full '- **Human review:** not needed — none.' | sed 's/^Tests pass.$/Replace [JIRA-XXXX] with your ticket./')" \
  '[]' alice
expect "placeholder inside a code fence is accepted" 0 \
  "$(full '- **Human review:** not needed — none.' | sed 's/^Tests pass.$/Example:\n\n```\n- [ ] JIRA: [JIRA-XXXX]\n```/')" \
  '[]' alice
expect_grep "a code fence is not a reason" "must include a reason" \
  "$(full "$(printf -- '- **Human review:** Recommended (human_review:recommended)\n```text\nReasonable default for now.\n```')")" \
  '["human_review:recommended"]' alice
expect "a quoted checklist in a fence is not an answer" 0 \
  "$(full '- **Human review:** not needed — none.' | sed 's/^Tests pass.$/Template:\n\n```\n- [ ] If this PR touches code that signs or publishes.\n```/')" \
  '[]' alice
expect_grep "a contradictory label echo is rejected" "states two different review levels" \
  "$(full '- **Human review:** Required (human_review:recommended) - changes signal handlers.')" \
  '["human_review:mandatory"]' alice
expect "an agreeing label echo is accepted" 0 \
  "$(full '- **Human review:** Required (label `human_review:mandatory`) - changes signal handlers.')" \
  '["human_review:mandatory"]' alice
expect "a prose mention of another label is a reason, not an echo" 0 \
  "$(full '- **Human review:** Recommended. This was escalated from human_review:mandatory after the label swap.')" \
  '["human_review:recommended"]' alice
CODESPAN_MD='**What does this PR do?**:
Uses `<!--` markers in the docs.

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** Recommended (human_review:recommended). Docs only.

**How to test the change?**:
Tests pass.

**For Datadog employees**:
- [ ] If this PR touches code that signs or publishes.
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect "a comment marker inside an inline code span is literal" 0 \
  "$CODESPAN_MD" '["human_review:recommended"]' alice
QUOTED_MD='**What does this PR do?**:
Does the thing.

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** not needed — docs only.

**How to test the change?**:
N/A.

**For Datadog employees**:
- [x] This PR doesn'\''t touch any of that.

Quoting the template:

````markdown
**Additional Notes**:
- Human review: required because signals.

```text
- [ ] JIRA: [JIRA-XXXX]
```
````'
expect "a four-backtick block keeps inner fences fenced" 0 "$QUOTED_MD" '[]' alice
FENCED_COMMENT='**What does this PR do?**:
Example showing the marker syntax:

```text
<!-- this is not a real comment -->
```

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** not needed — docs only.
<!-- Anything else we should know when reviewing? -->

**How to test the change?**:
N/A.

**For Datadog employees**:
- [x] This PR doesn'\''t touch any of that.'
expect "a literal comment marker inside a fence is kept" 0 "$FENCED_COMMENT" '[]' alice
NESTED_CLOSE=$(cat <<'EOF'
**What does this PR do?**:
x

**Motivation**:
y

**Additional Notes**:
- **Human review:** not needed — none.

**How to test the change?**:
```text
- [ ] JIRA: [JIRA-XXXX]
````

- [ ] JIRA: [JIRA-XXXX]

**For Datadog employees**:
- [x] JIRA: PROF-7
EOF
)
expect "a longer close fence ends the block (pins >= over >)" 1 "$NESTED_CLOSE" '[]' alice

# --- markdown headings accepted ---
MD_BODY='## What does this PR do?
Does the thing.

## Motivation
Because.

## Additional Notes
- Human review: not needed — docs only.

## How to test the change?
N/A.

## For Datadog employees
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect "markdown headings accepted" 0 "$MD_BODY" '[]' alice
expect "backticks in a backtick opener's info string do not hide headings" 0 \
  "$(printf '%s\n%s' '```lang`name' "$MD_BODY")" '[]' alice
expect_grep "backticks in a tilde opener's info string do not prevent fencing" \
  "missing required PR template section" "$(printf '%s\n%s' '~~~lang`name' "$MD_BODY")" '[]' alice
expect "inline tildes on the Additional Notes heading do not hide the assessment" 0 \
  "$(sed 's/^## Additional Notes$/& ~~~text/' <<<"$MD_BODY")" '[]' alice
UNCHECKED_MD=$(sed "s/^- \[x\] This PR doesn't/- [ ] This PR doesn't/" <<<"$MD_BODY")
expect_grep "inline tildes on the employees heading do not hide an unchecked checklist" \
  "security review checklist.*has no option checked" \
  "$(sed 's/^## For Datadog employees$/& ~~~text/' <<<"$UNCHECKED_MD")" '[]' alice
expect_grep "a fenced checked box does not satisfy the employees checklist" \
  "security review checklist.*has no option checked" \
  "$(printf '%s\n%s\n' "$UNCHECKED_MD" $'```text\n- [x] This PR doesn\'t touch any of that.\n```')" \
  '[]' alice

# --- human review assessment and label agreement ---
expect "required with mandatory label" 0 "$(full '- **Human review:** Required. Signal handling.')" \
  '["human_review:mandatory"]' alice
expect "required without label" 1 "$(full '- **Human review:** Required. Signal handling.')" '[]' alice
expect_grep "required without label names the agreement" "expects label: human_review:mandatory" \
  "$(full '- **Human review:** Required. Signal handling.')" '[]' alice
expect "recommended body with mandatory label" 1 \
  "$(full '- **Human review:** Recommended. Touches native code.')" '["human_review:mandatory"]' alice
expect "not needed with no label" 0 "$(full '- **Human review:** not needed — docs only.')" '[]' alice
expect "not needed with a label" 1 "$(full '- **Human review:** not needed — docs only.')" \
  '["human_review:recommended"]' alice
expect "not required accepted" 0 "$(full '- **Human review:** not required — CI covers it.')" '[]' alice
expect "mandatory accepted as required" 0 "$(full '- **Human review:** mandatory — signal handling.')" \
  '["human_review:mandatory"]' alice
expect_grep "missing assessment is rejected" "missing Human review assessment" "$(full '')" '[]' alice
expect_grep "no reason is rejected" "must include a reason" \
  "$(full '- **Human review:** Recommended (human_review:recommended)')" \
  '["human_review:recommended"]' alice
CONFLICT='**What does this PR do?**:
x

**Motivation**:
y

**Additional Notes**:
- Human review: required because signals.
- Human review: not needed — small.

**How to test the change?**:
z

**For Datadog employees**:
- [x] This PR doesn'\''t touch any of that.'
expect_grep "conflicting assessments are rejected" "conflicting Human review assessments" \
  "$CONFLICT" '[]' alice
expect "both labels conflict" 1 \
  "$(full '- **Human review:** Required. Signals.')" \
  '["human_review:mandatory","human_review:recommended"]' alice
expect_grep "unknown human_review label rejected" "unknown human_review label" \
  "$(full '- **Human review:** not needed — none.')" '["human_review:urgent"]' alice
expect "label mention in prose states the level" 0 \
  "$(full '- Human review: a human reviewer must review this PR (label `human_review:mandatory`); the code was largely agent-written.')" \
  '["human_review:mandatory"]' alice
expect "prose before the label mention is a reason" 0 \
  "$(full '- Human review: a human reviewer must review this PR because it changes signal handlers (label human_review:mandatory).')" \
  '["human_review:mandatory"]' alice
expect "label mention without a matching label" 1 \
  "$(full '- Human review: a human reviewer must review this PR (label `human_review:mandatory`); the code was largely agent-written.')" \
  '[]' alice

# --- code fences: a heading or assessment inside a fence is not parsed ---
FENCED_BODY='```
**What does this PR do?**: fake
```

**What does this PR do?**:
real

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** not needed — none.

**How to test the change?**:
ok

**For Datadog employees**:
- [x] This PR doesn'\''t touch any of that.'
expect "fenced heading is not a section" 0 "$FENCED_BODY" '[]' alice

# --- exemptions ---
expect "bot login exempt" 0 "empty body" '[]' "app/dependabot"
expect "bot suffix exempt" 0 "empty body" '[]' "someone[bot]"
expect "PR_IS_BOT exempt" 0 "empty body" '[]' "someone" PR_IS_BOT=true
expect "fork exempt" 0 "empty body" '[]' alice PR_IS_FORK=true
expect "bot suffix only at the end" 1 "empty body" '[]' "bot[bot]-impostor"
expect_grep "impostor is not exempt" "conventions check failed" "empty body" '[]' "bot[bot]-impostor"

# --- labels env robustness ---
expect "empty labels env defaults to none" 1 \
  "$(full '- **Human review:** Recommended. Touches native code.')" '' alice
expect_grep "invalid labels JSON fails loudly" "invalid PR_LABELS JSON" \
  "$(full '- **Human review:** not needed — none.')" 'not-json' alice
expect "empty PR_LABELS with not-needed body" 0 "$MD_BODY" '' alice


# --- scanner edge cases (round-5) ---
SPANRUN_MD='**What does this PR do?**:
Text ``a``b`` more.

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** Recommended (human_review:recommended). Docs only.

**How to test the change?**:
Tests pass.

**For Datadog employees**:
- [ ] If this PR touches code that signs or publishes.
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect "a span closing inside a longer backtick run is not an unclosed fence" 0 \
  "$SPANRUN_MD" '["human_review:recommended"]' alice
INTERLEAVE_MD='**What does this PR do?**:
Note <!-- ``-->`` --> hidden.

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** Recommended (human_review:recommended). Docs only.

**How to test the change?**:
Tests pass.

**For Datadog employees**:
- [ ] If this PR touches code that signs or publishes.
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect "a code span pairing across a comment closer is not treated as span content" 0 \
  "$INTERLEAVE_MD" '["human_review:recommended"]' alice
EMPTYFENCE_MD='**What does this PR do?**:
```
```

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** Recommended (human_review:recommended). Docs only.

**How to test the change?**:
Tests pass.

**For Datadog employees**:
- [ ] If this PR touches code that signs or publishes.
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect_grep "a section containing only an empty code fence is unfilled" "empty PR template section" \
  "$EMPTYFENCE_MD" '["human_review:recommended"]' alice


# --- round-6 scanner regressions ---
MULTILINE_MD='**What does this PR do?**:
Does the thing.

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** Recommended (human_review:recommended). Docs only.

**How to test the change?**:
<!-- Multiline template instruction
     spanning lines with no answer -->

**For Datadog employees**:
- [ ] If this PR touches code that signs or publishes.
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect_grep "a multiline template comment is not an answer" "empty PR template section" \
  "$MULTILINE_MD" '["human_review:recommended"]' alice
UNMATCHED_MD='**What does this PR do?**:
Uses a stray ` mark. <!-- filled with JIRA: [JIRA-XXXX] -->

**Motivation**:
Because.

**Additional Notes**:
- **Human review:** Recommended (human_review:recommended). Docs only.

**How to test the change?**:
Tests pass.

**For Datadog employees**:
- [ ] If this PR touches code that signs or publishes.
- [x] This PR doesn'\''t touch any of that.
- [x] JIRA: PROF-7'
expect "a comment after an unmatched backtick stays comment-hidden" 0 \
  "$UNMATCHED_MD" '["human_review:recommended"]' alice

# --- author tier (PROF-17246 calibration) ---
expect "author tier: label agrees with the tier statement" 0 \
  "$(full '- **Human review assessment:** Author self-review: the change is docs-only with hermetic tests')" \
  '["human_review:author"]' alice
expect_grep "author tier: bare tier name is not a reason" "must include a reason" \
  "$(full '- **Human review assessment:** Author self-review')" \
  '["human_review:author"]' alice
expect "author tier: because-clause after the tier name counts" 0 \
  "$(full '- **Human review assessment:** Author self-review because the change is comment-only')" \
  '["human_review:author"]' alice
expect_grep "author tier: waiver without recommended is rejected" "human_review:waived" \
  "$(full '- **Human review assessment:** Author review is sufficient because the change is docs-only')" \
  '["human_review:author", "human_review:waived"]' alice
expect "author tier: cased label variant agrees after normalization" 0 \
  "$(full '- **Human review assessment:** Author self-review: the change is docs-only with hermetic tests')" \
  '["human_review:Author"]' alice
expect_grep "unknown human_review label is rejected" "unknown human_review label" \
  "$(full '- **Human review assessment:** Recommended. Docs only.')" \
  '["human_review:recommended", "human_review:bogus"]' alice

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
