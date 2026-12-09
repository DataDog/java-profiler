#!/bin/bash
# Copyright 2026, Datadog, Inc.
# Hermetic tests for utils/babysit-retry-guard.py (the babysit-pr same-SHA retry
# guard). The gh stub serves only the two REST reads the guard needs from
# per-case fixture files and records every call; anything else fails the guard,
# which proves the decision needs no check data (the race is a replacement run
# that has not published a matching check yet). Every guard branch gets a case.
set -u
FAILED=0
export PYTHONDONTWRITEBYTECODE=1 GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() { TESTS=$((TESTS + 1)); FAILED=$((FAILED + 1)); echo "FAIL: $*" >&2; }
TESTS=0

GUARD="$TEMP_DIR/utils/babysit-retry-guard.py"
mkdir -p "$TEMP_DIR/utils" "$TEMP_DIR/bin" "$TEMP_DIR/cases"
cp "$(dirname "$0")/../babysit-retry-guard.py" "$GUARD"

CALLS="$TEMP_DIR/calls.log"
: > "$CALLS"

# The stub: `api repos/<repo>/actions/runs/<id>` reads detail-<id>.json;
# `api repos/<repo>/actions/workflows/<id>/runs?...` reads list.json. A missing
# fixture makes the call fail, which is the guard's error branch.
cat > "$TEMP_DIR/bin/gh" <<EOF
#!/bin/bash
echo "gh \$*" >> "$CALLS"
case "\$1 \$2" in
  api\ repos/*/actions/runs/*)
    cat "$TEMP_DIR/cases/detail-\${2##*/}.json" ;;
  api\ repos/*/actions/workflows/*/runs*)
    cat "$TEMP_DIR/cases/list.json" ;;
  *)
    echo "gh stub: unexpected call: \$*" >&2; exit 1 ;;
esac
EOF
chmod +x "$TEMP_DIR/bin/gh"

# run_guard <failed-run-id> -> decision line on stdout; exit status in GUARD_RC
run_guard() {
  GUARD_OUT=$(GH="$TEMP_DIR/bin/gh" python3 "$GUARD" --run "$1" \
    --repo datadog/java-profiler 2>"$TEMP_DIR/err")
  GUARD_RC=$?
}

detail() { # <run-id> <json> — write the failed-run fixture
  printf '%s' "$2" > "$TEMP_DIR/cases/detail-$1.json"
}
list() { printf '%s' "$1" > "$TEMP_DIR/cases/list.json"; }

FAILED_RUN=46878498600
BRANCH=prof-16995
SHA=fc73cdac36abac098cf252e94f07f5cd6cc39d23
DETAIL="{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"status\":\"completed\"}"

# A run in the listing: run_json <id> <status> <event> <sha>
run_json() {
  printf '{"id":%s,"status":"%s","event":"%s","head_sha":"%s"}' "$1" "$2" "$3" "$4"
}

# 1. The core race: an active same-PR/workflow/SHA replacement that has not
#    published a matching check. No check fixture exists at all, so if the
#    guard consulted checks it would fail — the decision must be `wait`.
detail "$FAILED_RUN" "$DETAIL"
list "{\"workflow_runs\":[$(run_json 46878498700 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "active same-SHA replacement must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 2. A queued replacement waits too (both ACTIVE statuses).
list "{\"workflow_runs\":[$(run_json 46878498701 queued pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "queued same-SHA replacement must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 3. A replacement on a different SHA is not a replacement: retry (a new
#    commit's run never supersedes the failed run's checks on this SHA).
list "{\"workflow_runs\":[$(run_json 46878498702 in_progress pull_request "$(printf 'a%.0s' {1..40})")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "different-SHA run must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 4. A push-event run on the same branch and SHA is not this PR's run: retry.
list "{\"workflow_runs\":[$(run_json 46878498703 in_progress push "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "push-event run must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 5. Completed runs (an older cancelled attempt, a finished rerun) never wait.
list "{\"workflow_runs\":[$(run_json 46878498699 completed pull_request "$SHA"),$(run_json 46878498704 completed pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "completed runs must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 6. Genuine failure, no replacement, across repeated polls: the guard says
#    retry every time — the one-rerun bound is the watcher's, not the guard's.
list "{\"workflow_runs\":[$(run_json $FAILED_RUN completed pull_request "$SHA")]}"
run_guard "$FAILED_RUN"; FIRST_RC=$GUARD_RC; FIRST_OUT=$GUARD_OUT
run_guard "$FAILED_RUN"
if [ $FIRST_RC -eq 0 ] && [[ "$FIRST_OUT" == retry:* ]] && [ $GUARD_RC -eq 0 ] \
  && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "genuine failure must retry on every poll (rc=$FIRST_RC/$GUARD_RC out=$FIRST_OUT/$GUARD_OUT)"; fi

# 7. The failed run itself already active (someone else re-ran it): wait — a
#    second rerun would be refused or redundant.
detail "$FAILED_RUN" "{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"status\":\"in_progress\"}"
list "{\"workflow_runs\":[$(run_json $FAILED_RUN in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "an already-active failed run must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"

# 8. A guard error (API failure) must not produce a decision: nonzero exit,
#    nothing on stdout — the watcher then skips the rerun that poll.
rm -f "$TEMP_DIR/cases/detail-$FAILED_RUN.json"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -ne 0 ] && [ -z "$GUARD_OUT" ]; then pass; else
  fail "API failure must exit nonzero with no decision (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 9. The guard reads only the two REST endpoints — never checks, never GraphQL,
#    never a rerun: the stub refuses every other call, so this also proves the
#    decision path never writes.
if grep -qE "check-runs|graphql|rerun" "$CALLS"; then
  fail "guard made an unexpected call: $(cat "$CALLS")"
else pass; fi

# 10. A non-numeric --run is a usage error, never a decision.
GUARD_OUT=$(GH="$TEMP_DIR/bin/gh" python3 "$GUARD" --run not-a-number 2>/dev/null)
if [ $? -ne 0 ] && [ -z "$GUARD_OUT" ]; then pass; else
  fail "non-numeric run id must be a usage error (out=$GUARD_OUT)"; fi

# 11. A branch name with URL-sensitive characters must reach the API encoded
#     (raw '+', '#', '&' or '%' would silently change the branch filter), and
#     the full query the stub sees is pinned against CALLS: the workflow id
#     (the detail fixture's workflow_id, not its run id), the encoded branch
#     and per_page — so a guard that queried the wrong workflow, dropped the
#     branch filter or lost per_page would still pass case 1 but fail here.
SPECIAL_BRANCH='fix/c++-alloc'
detail "$FAILED_RUN" "{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$SPECIAL_BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"status\":\"completed\"}"
list "{\"workflow_runs\":[$(run_json 46878498705 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]] \
  && grep -q "actions/workflows/123456/runs?branch=fix%2Fc%2B%2B-alloc&per_page=100" "$CALLS"; then pass; else
  fail "special-chars branch must be encoded and still wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"

echo "babysit-retry-guard: $((TESTS - FAILED))/$TESTS passed"
[ $FAILED -eq 0 ]
