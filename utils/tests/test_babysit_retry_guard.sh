#!/bin/bash
# Copyright 2026, Datadog, Inc.
# Hermetic tests for utils/babysit-retry-guard.py (the babysit-pr same-SHA retry
# guard). The gh stub serves only the three REST reads the guard needs from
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

# The stub: `api repos/<repo>/actions/runs/<id>` reads detail-<id>.json,
# `api repos/<repo>/actions/runs/<id>/jobs?...` reads jobs-<id>.json and
# `api repos/<repo>/actions/workflows/<id>/runs?...` reads list.json. A missing
# fixture makes the call fail, which is the guard's error branch.
cat > "$TEMP_DIR/bin/gh" <<EOF
#!/bin/bash
echo "gh \$*" >> "$CALLS"
case "\$1 \$2" in
  api\ repos/*/contents/*)
    ref=\${2##*?ref=}; sref=\${ref//\//_}
    if [ -f "$TEMP_DIR/cases/wf-\$sref.json" ]; then
      cat "$TEMP_DIR/cases/wf-\$sref.json"
    elif [ -f "$TEMP_DIR/cases/workflow-file.json" ]; then
      cat "$TEMP_DIR/cases/workflow-file.json"
    else
      exit 1
    fi ;;
  api\ repos/*/actions/runs/*/jobs*)
    id=\${2#*actions/runs/}; id=\${id%%/*}
    pg=\${2##*page=}
    if [ -f "$TEMP_DIR/cases/jobs-\$id-p\$pg.json" ]; then
      cat "$TEMP_DIR/cases/jobs-\$id-p\$pg.json"
    else
      cat "$TEMP_DIR/cases/jobs-\$id.json"
    fi ;;
  api\ repos/*/actions/runs/*)
    cat "$TEMP_DIR/cases/detail-\${2##*/}.json" ;;
  api\ repos/*/actions/workflows/*/runs*)
    pg=\${2##*page=}
    if [ -f "$TEMP_DIR/cases/list-p\$pg.json" ]; then
      cat "$TEMP_DIR/cases/list-p\$pg.json"
    else
      cat "$TEMP_DIR/cases/list.json"
    fi ;;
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
jobs() { # <run-id> <json> — write the run's jobs fixture (every page)
  printf '%s' "$2" > "$TEMP_DIR/cases/jobs-$1.json"
}
jobs_page() { # <run-id> <page> <json> — fixture for exactly that page
  printf '%s' "$3" > "$TEMP_DIR/cases/jobs-$1-p$2.json"
}
list() { # <json> — write the runs fixture (total_count auto-injected)
  case "$1" in
    *total_count*) printf '%s' "$1" > "$TEMP_DIR/cases/list.json" ;;
    *) python3 - "$TEMP_DIR/cases/list.json" "$1" <<'PY'
import json, sys
runs = json.loads(sys.argv[2])["workflow_runs"]
json.dump({"total_count": len(runs), "workflow_runs": runs}, open(sys.argv[1], "w"))
PY
      ;;
  esac
}
list_raw() { printf '%s' "$1" > "$TEMP_DIR/cases/list.json"; }
# The workflow file the guard fetches to detect a run-level (top-level)
# concurrency group; the default has only job-level groups (ci-opt-in.yml).
wf() { # <yaml body>
  printf '{"content": "%s", "encoding": "base64"}' \
    "$(printf '%s' "$1" | base64 | tr -d '\n')" > "$TEMP_DIR/cases/workflow-file.json"
}
wf 'name: CI Opt-In
on:
  pull_request:
    types: [synchronize, reopened, labeled]
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1-release
'

FAILED_RUN=46878498600
BRANCH=prof-16995
SHA=fc73cdac36abac098cf252e94f07f5cd6cc39d23
DETAIL="{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci-opt-in.yml\",\"pull_requests\":[{\"number\":1104}],\
\"status\":\"completed\"}"
# The failed run's jobs: one skipped (quarantined cell — must not count toward
# overlap) and one failed job (the group that the retry re-enters).
FAILED_JOBS='{"total_count":2,"jobs":[{"name":"quarantined cell","conclusion":"skipped"},{"name":"test-matrix / linux cell","conclusion":"failure"}]}'

# A run in the listing: run_json <id> <status> <event> <sha> [pr-number]
run_json() {
  local prs=""
  if [ $# -ge 5 ]; then prs=",\"pull_requests\":[{\"number\":$5}]"; fi
  printf '{"id":%s,"status":"%s","event":"%s","head_sha":"%s"%s}' \
    "$1" "$2" "$3" "$4" "$prs"
}
# A candidate's jobs whose non-skipped names overlap the failed run's group.
OVERLAP_JOBS='{"total_count":1,"jobs":[{"name":"test-matrix / linux cell","conclusion":null,"status":"in_progress"}]}'

# 1. The core race: an active same-PR/workflow/SHA replacement that has not
#    published a matching check. No check fixture exists at all, so if the
#    guard consulted checks it would fail — the decision must be `wait`.
detail "$FAILED_RUN" "$DETAIL"
jobs "$FAILED_RUN" "$FAILED_JOBS"
jobs 46878498700 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498700 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "active same-SHA replacement must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 2. A queued replacement waits too (a run not yet completed, whatever the
#    status name, may publish fresh checks).
jobs 46878498701 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498701 queued pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "queued same-SHA replacement must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 3. A replacement on a different SHA is not a replacement: retry (a new
#    commit's run never supersedes the failed run's checks on this SHA). No
#    jobs fixture exists for it, proving the guard never reads its jobs.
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
#    second rerun would be refused or redundant (its own jobs overlap).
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
detail "$FAILED_RUN" "$DETAIL"

# 9. The guard reads only the three REST endpoints — never checks, never
#    GraphQL, never a rerun: the stub refuses every other call, so this also
#    proves the decision path never writes.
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
jobs 46878498705 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498705 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]] \
  && grep -q "actions/workflows/123456/runs?branch=fix%2Fc%2B%2B-alloc&head_sha=" "$CALLS"; then pass; else
  fail "special-chars branch must be encoded and still wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"

# 12. A different opt-in's active run (here CI Opt-In's asan job against a
#     failed release run; job names disjoint) has its own concurrency group:
#     the retry is safe and the watcher must not burn its window waiting.
jobs 46878498706 '{"total_count":2,"jobs":[{"name":"test-asan / linux cell","conclusion":null,"status":"in_progress"},{"name":"test-matrix","conclusion":"skipped","status":"completed"}]}'
list "{\"workflow_runs\":[$(run_json 46878498706 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "active run with disjoint jobs must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 13. An active run whose jobs are all skipped or whose page is truncated
#     leaves its groups unknown — a run-level group (the baseline CI Run) is
#     held by the run itself, not its jobs — so the guard fails safe and
#     waits. The skipped fixture reuses the failed run's job name, proving
#     the filter is on conclusion, not on the name alone.
jobs 46878498707 '{"total_count":2,"jobs":[{"name":"test-matrix / linux cell","conclusion":"skipped"},{"name":"fuzz","conclusion":"skipped"}]}'
list "{\"workflow_runs\":[$(run_json 46878498707 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "all-skipped active run must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 14. A candidate with more jobs than one page: the guard follows pages —
#     the blocking caller lives only on page 2, so a single-page read would
#     wrongly retry.
jobs_page 46878498708 1 '{"total_count":3,"jobs":[{"name":"test-asan / a","conclusion":null,"status":"in_progress"},{"name":"test-asan / b","conclusion":null,"status":"in_progress"}]}'
jobs_page 46878498708 2 '{"total_count":3,"jobs":[{"name":"test-matrix / linux cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498708 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "candidate jobs on later pages must be read (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 15. An undocumented REST status (a run that is neither completed nor in the
#     old queued/in_progress pair) is still active: wait.
jobs 46878498709 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498709 pending pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "pending-status overlapping run must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 16. A run that failed before any job ran (workflow-level failure, empty
#     jobs) exposes no provable group: fail safe, wait on the active run even
#     though its jobs are disjoint.
jobs "$FAILED_RUN" '{"total_count":0,"jobs":[]}'
jobs 46878498710 '{"total_count":1,"jobs":[{"name":"test-asan / linux cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498710 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "failed run with no jobs must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 17. An active run of ANOTHER PR that shares the branch name and head SHA
#     holds its own PR-scoped group (both group kinds embed the PR number):
#     never a blocker, even with overlapping job names. No jobs fixture
#     exists for it, proving the exclusion happens before its jobs are read.
list "{\"workflow_runs\":[$(run_json 46878498711 in_progress pull_request "$SHA" 999)]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]] \
    && [[ "$GUARD_OUT" == *"active runs of other PRs: 1)"* ]]; then pass; else
  fail "other-PR run sharing the branch must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 18. Two attempts of a run-level-group workflow (baseline ci.yml) with
#     disjoint rerun jobs (rerun --failed of different jobs) still share the
#     run-held pr-ci_<pr> group: wait, not retry.
wf 'name: CI Run
concurrency:
  group: pr-ci_1104
  cancel-in-progress: true
on:
  pull_request:
jobs:
  test-matrix:
'
detail "$FAILED_RUN" "{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci.yml\",\"pull_requests\":[{\"number\":1104}],\
\"status\":\"completed\"}"
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"script-tests","conclusion":"failure"}]}'
jobs 46878498712 '{"total_count":1,"jobs":[{"name":"release-automation-tests","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498712 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "disjoint rerun jobs of a run-level-group workflow must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 19. When the workflow file cannot be fetched, the guard cannot prove the
#     candidate holds no run-level group: fail safe and wait.
rm -f "$TEMP_DIR/cases/workflow-file.json"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "workflow-file fetch failure must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
wf 'name: CI Opt-In
on:
  pull_request:
    types: [synchronize, reopened, labeled]
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1-release
'

# 20. A run detail without a workflow path cannot have its group level
#     read: fail safe and wait even though the candidate's jobs are disjoint.
detail "$FAILED_RUN" "{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"status\":\"completed\"}"
jobs 46878498713 '{"total_count":1,"jobs":[{"name":"release-automation-tests","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498713 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "missing workflow path must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"

# 21. A failed run whose payload carries no PR numbers cannot exclude anyone:
#     an overlapping candidate that does carry PR numbers still waits. Pins
#     the `not failed_prs or` clause in the same-PR filter.
detail "$FAILED_RUN" "{\"id\":$FAILED_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci-opt-in.yml\",\"status\":\"completed\"}"
list "{\"workflow_runs\":[$(run_json 46878498716 in_progress pull_request "$SHA" 999)]}"
jobs 46878498716 "$OVERLAP_JOBS"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "failed run without PR numbers must keep PR-carrying candidates (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"

# 22. The no-jobs fail-safe waits on the first SAME-PR candidate, never on an
#     other-PR run that shares the branch: the listing's other-PR run (999)
#     must be skipped for the same-PR run behind it.
jobs "$FAILED_RUN" '{"total_count":0,"jobs":[]}'
list "{\"workflow_runs\":[$(run_json 46878498717 in_progress pull_request "$SHA" 999),$(run_json 46878498718 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == *"run 46878498718"* ]]; then pass; else
  fail "no-jobs wait must name the same-PR run, not the other-PR run (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 23. A workflow file whose blob carries no inline content cannot prove the
#     absence of a run-level group: fail safe and wait on disjoint jobs.
wf ''
jobs 46878498719 '{"total_count":1,"jobs":[{"name":"release-automation-tests","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498719 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "empty workflow blob must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 24. A top-level group declared with a quoted key is still a run-level group.
wf 'name: CI Run
"concurrency":
  group: pr-ci_1104
'
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "quoted top-level concurrency key must be detected (rc=$GUARD_RC out=$GUARD_OUT)"; fi
wf 'name: CI Opt-In
on:
  pull_request:
    types: [synchronize, reopened, labeled]
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1-release
'

# 25. In a run-level-group workflow the wait names the candidate that the
#     overlap loop selected, not the first same-PR candidate: a disjoint
#     first candidate must not overwrite a later overlapping one.
wf 'name: CI Run
concurrency:
  group: pr-ci_1104
'
jobs 46878498720 '{"total_count":2,"jobs":[{"name":"release-automation-tests","conclusion":null,"status":"in_progress"},{"name":"test-matrix","conclusion":"skipped","status":"completed"}]}'
jobs 46878498721 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498720 in_progress pull_request "$SHA"),$(run_json 46878498721 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == *"run 46878498721"* ]]; then pass; else
  fail "overlap-selected candidate must win over the first disjoint one (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# The merge-ref cases pin which workflow revision decides the run-level
# group question: wf_ref writes the fixture for one git revision at a time
# (a missing revision 404s once the shared default fixture is off).
wf_ref() { # <git ref> <yaml body>
  local sref=${1//\//_}
  printf '{"content": "%s", "encoding": "base64"}' \
    "$(printf '%s' "$2" | base64 | tr -d '\n')" > "$TEMP_DIR/cases/wf-$sref.json"
}
wf_default_off() { rm -f "$TEMP_DIR/cases/workflow-file.json"; }
wf_default_on() {
  wf 'name: CI Opt-In
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1-release
'
}
MERGE_REF="refs/pull/1104/merge"
DISJOINT_JOBS='{"total_count":2,"jobs":[{"name":"release-automation-tests","conclusion":null,"status":"in_progress"},{"name":"test-matrix","conclusion":"skipped","status":"completed"}]}'

# 26. The Bits repro: a branch predating the opt-in workflow — the file is
#     absent at the branch head (404) but the PR merge ref GitHub executed
#     carries it with job-level groups only: the retry is safe.
wf_default_off
wf_ref "$MERGE_REF" 'name: CI Opt-In
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1104-release
'
jobs 46878498722 "$DISJOINT_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498722 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "absent-at-head file must be read from the merge ref (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 27. The file absent at BOTH revisions (a workflow deleted later): no
#     readable revision can prove a job-level-only structure, fail safe.
rm -f "$TEMP_DIR/cases/wf-"*.json
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "no readable workflow revision must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 28. The merge ref is the only revision consulted for a pull-request run:
#     a run-level group at the merge ref waits even though the head copy
#     says job-level only (proving the head copy is never read).
wf_ref "$MERGE_REF" 'name: CI Run
concurrency:
  group: pr-ci_1104
'
wf_ref "$SHA" 'name: CI Opt-In
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1104-release
'
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "merge-ref revision must decide over the head copy (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 29. A push-event run never consults the merge ref (it ran the branch head):
#     job-level-only at the head retries, and no refs/pull call is made.
rm -f "$TEMP_DIR/cases/wf-"*.json
jobs "$FAILED_RUN" "$FAILED_JOBS"
detail "$FAILED_RUN" '{"id":'"$FAILED_RUN"',"workflow_id":123456,"name":"CI Run","head_branch":"'"$BRANCH"'","head_sha":"'"$SHA"'","event":"push","path":".github/workflows/ci-opt-in.yml","pull_requests":[{"number":1104}],"status":"completed"}'
wf_ref "$SHA" 'name: CI Opt-In
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1104-release
'
: > "$CALLS"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]] && ! grep -q "refs/pull" "$CALLS"; then pass; else
  fail "push-event run must read only the branch head (rc=$GUARD_RC out=$GUARD_OUT)"; fi
detail "$FAILED_RUN" "$DETAIL"

# 30. A pull-request run whose merge ref cannot be read (transient API error,
#     ref not materialized) fails safe to wait even when the head copy says
#     job-level only — the head copy is a guess for what the run executed.
rm -f "$TEMP_DIR/cases/wf-"*.json
jobs "$FAILED_RUN" "$FAILED_JOBS"
wf_ref "$SHA" 'name: CI Opt-In
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1104-release
'
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "unreadable merge ref must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

wf_default_on

# 31. Two attempts with different ASan matrix cells of the same caller: the
#     cells hold ONE job-level group (pr-ci-optin-<pr>-asan), so name
#     disjointness must not fool the guard into cancelling the active
#     attempt — jobs compare by caller.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (ax)","conclusion":"failure"}]}'
jobs 46878498723 '{"total_count":1,"jobs":[{"name":"test-asan / cell (by)","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498723 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "matrix cells of one caller share its group and must wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 32. A succeeded job never counts on the retry side: rerun --failed
#     re-executes only the failed jobs, so an active release-only run does
#     not block the retry of a failed ASan cell of the same PR.
jobs "$FAILED_RUN" '{"total_count":2,"jobs":[{"name":"test-release / cell","conclusion":"success"},{"name":"test-asan / cell","conclusion":"failure"}]}'
jobs 46878498724 '{"total_count":2,"jobs":[{"name":"test-release / cell","conclusion":null,"status":"in_progress"},{"name":"test-asan","conclusion":"skipped","status":"completed"}]}'
list "{\"workflow_runs\":[$(run_json 46878498724 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "succeeded failed-run job must not count toward the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 33. A candidate beyond the page cap (10 pages of 100) still has unknown
#     groups: fail safe and wait.
jobs 46878498725 '{"total_count":1200,"jobs":[{"name":"test-asan / a","conclusion":null,"status":"in_progress"},{"name":"test-asan / b","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498725 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "page-capped candidate jobs must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 34. rerun --failed also re-executes cancelled and timed-out jobs, not
#     only failures: with a failure on another caller, only the cancelled
#     job's caller matches the candidate, so counting failures alone would
#     wrongly retry and cancel it.
jobs "$FAILED_RUN" '{"total_count":2,"jobs":[{"name":"test-release / cell","conclusion":"failure"},{"name":"test-asan / cell (cz)","conclusion":"cancelled"}]}'
jobs 46878498726 '{"total_count":1,"jobs":[{"name":"test-asan / cell (dw)","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498726 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "cancelled failed-run job must count toward the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 35. A candidate's already-completed job holds no group anymore: a
#     succeeded asan cell in the candidate must not block the retry of a
#     failed asan cell while only the release cell still runs.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (ev)","conclusion":"failure"}]}'
jobs 46878498727 '{"total_count":2,"jobs":[{"name":"test-asan / cell (fu)","conclusion":"success","status":"completed"},{"name":"test-release / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498727 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "completed candidate job must not hold its group (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 36. A job skipped by a failed dependency is re-executed by rerun
#     --failed together with its whole cell family; the failed upstream
#     itself carries the caller prefix, so the group already blocks and
#     the candidate waits.
jobs "$FAILED_RUN" '{"total_count":2,"jobs":[{"name":"test-asan / cache-jdks","conclusion":"failure"},{"name":"test-asan / cell (gt)","conclusion":"skipped"}]}'
jobs 46878498728 '{"total_count":1,"jobs":[{"name":"test-asan / cell (hs)","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498728 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "dependency-skipped cell family must block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 37. A label-gated top-level skip (bare name, no caller prefix) never
#     reruns: a failed release opt-in run must not wait on an active ASan
#     run of the same PR and commit.
jobs "$FAILED_RUN" '{"total_count":3,"jobs":[{"name":"test-release / cell (rq)","conclusion":"failure"},{"name":"test-asan","conclusion":"skipped"},{"name":"test-tsan","conclusion":"skipped"}]}'
jobs 46878498729 '{"total_count":2,"jobs":[{"name":"test-asan / cell (hs)","conclusion":null,"status":"in_progress"},{"name":"test-release","conclusion":"skipped","status":"completed"}]}'
list "{\"workflow_runs\":[$(run_json 46878498729 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "label-gated skip must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 38. A caller job carrying its own matrix suffix still keys by the bare
#     caller: cells of build (x86) and build (amd64) share one group.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"build (x86) / unit","conclusion":"failure"}]}'
jobs 46878498730 '{"total_count":1,"jobs":[{"name":"build (amd64) / unit","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498730 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "matrix-suffixed caller must key by the bare caller (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 39. A multi-page candidate is read whole before the groups compare: a
#     truncated read would turn this provable retry into a permanent wait.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
jobs_page 46878498731 1 "$(python3 -c 'import json; print(json.dumps({"total_count":150,"jobs":[{"name":"filler %d"%i,"conclusion":"success","status":"completed"} for i in range(99)]+[{"name":"test-asan","conclusion":"skipped","status":"completed"}]}))')"
jobs_page 46878498731 2 "$(python3 -c 'import json; print(json.dumps({"total_count":150,"jobs":[{"name":"filler1 %d"%i,"conclusion":"success","status":"completed"} for i in range(49)]+[{"name":"other-caller / cell","conclusion":None,"status":"in_progress"}]}))')"
list "{\"workflow_runs\":[$(run_json 46878498731 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "multi-page candidate must be read whole (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 40. A fork run's payload carries no PR number, so the merge revision it
#     executed cannot be named: the run-level group is unknown, and the
#     guard waits even though the visible jobs look disjoint.
FORK_RUN=46878498601
detail "$FORK_RUN" "{\"id\":$FORK_RUN,\"workflow_id\":123456,\"name\":\"CI Opt-In\",\
\"head_branch\":\"fork-branch\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci-opt-in.yml\",\"status\":\"completed\"}"
jobs "$FORK_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
jobs 46878498732 '{"total_count":1,"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498732 in_progress pull_request "$SHA")]}"
run_guard "$FORK_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "fork run without PR number must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 41. The page cap is ten: a candidate that completes exactly at page ten
#     is read whole and proves its groups; a lower cap would make it
#     unknown and wait forever.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
jobs_page 46878498733 1 "$(python3 -c 'import json; print(json.dumps({"total_count":1000,"jobs":[{"name":"filler %d"%i,"conclusion":"success","status":"completed"} for i in range(99)]+[{"name":"test-asan","conclusion":"skipped","status":"completed"}]}))')"
for pg in 2 3 4 5 6 7 8 9; do
  jobs_page 46878498733 "$pg" "$(python3 -c 'import json; print(json.dumps({"total_count":1000,"jobs":[{"name":"filler %d"%i,"conclusion":"success","status":"completed"} for i in range(100)]}))')"
done
jobs_page 46878498733 10 "$(python3 -c 'import json; print(json.dumps({"total_count":1000,"jobs":[{"name":"filler9 %d"%i,"conclusion":"success","status":"completed"} for i in range(99)]+[{"name":"other-caller / cell","conclusion":None,"status":"in_progress"}]}))')"
list "{\"workflow_runs\":[$(run_json 46878498733 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "page-ten completion must be read whole (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 42. A malformed pull_requests entry (no number) is as unprovable as a
#     fork run: the merge ref cannot be named, so the guard waits.
MAL_RUN=46878498602
detail "$MAL_RUN" "{\"id\":$MAL_RUN,\"workflow_id\":123456,\"name\":\"CI Opt-In\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci-opt-in.yml\",\"pull_requests\":[{\"url\":\"x\"}],\"status\":\"completed\"}"
jobs "$MAL_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
jobs 46878498734 '{"total_count":1,"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498734 in_progress pull_request "$SHA")]}"
run_guard "$MAL_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "malformed pull_requests entry must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 43. pull_request_target runs execute the base branch's workflow — a
#     revision the guard cannot name — so the run-level group is unknown
#     and the guard waits.
TARGET_RUN=46878498603
detail "$TARGET_RUN" "{\"id\":$TARGET_RUN,\"workflow_id\":123456,\"name\":\"CI\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request_target\",\
\"path\":\".github/workflows/ci.yml\",\"pull_requests\":[{\"number\":1104}],\"status\":\"completed\"}"
jobs "$TARGET_RUN" '{"total_count":1,"jobs":[{"name":"test-matrix / linux cell","conclusion":"failure"}]}'
jobs 46878498735 '{"total_count":1,"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498735 in_progress pull_request "$SHA" 1104)]}"
run_guard "$TARGET_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "pull_request_target run must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR/cases/detail-$TARGET_RUN.json"

# 44. A jobs response without total_count cannot prove the list complete:
#     the candidate's groups are unknown and the guard waits.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
printf '%s' '{"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}' > "$TEMP_DIR/cases/jobs-46878498736.json"
list "{\"workflow_runs\":[$(run_json 46878498736 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "missing total_count must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 45. A candidate that completes exactly on page one (len == total_count)
#     is complete: the guard must not fetch a second page and fall to
#     unknown on a 10-page walk over an empty tail.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
jobs_page 46878498737 1 "$(python3 -c 'import json; print(json.dumps({"total_count":100,"jobs":[{"name":"filler %d"%i,"conclusion":"success","status":"completed"} for i in range(98)]+[{"name":"test-asan","conclusion":"skipped","status":"completed"}]+[{"name":"other-caller / cell","conclusion":None,"status":"in_progress"}]}))')"
jobs_page 46878498737 2 '{"total_count":100,"jobs":[]}'
list "{\"workflow_runs\":[$(run_json 46878498737 in_progress pull_request "$SHA")]}"
: > "$CALLS"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]] \
    && ! grep -q "runs/46878498737/jobs?per_page=100&page=2" "$CALLS"; then pass; else
  fail "exact page completion must stop at page one (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 46. Two PRs share the branch: the payload does not say which merge ref
#     the run executed, so the run-level group is unknown and the guard
#     waits.
TWOPR_RUN=46878498604
detail "$TWOPR_RUN" "{\"id\":$TWOPR_RUN,\"workflow_id\":123456,\"name\":\"CI\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci.yml\",\"pull_requests\":[{\"number\":1104},{\"number\":1105}],\"status\":\"completed\"}"
jobs "$TWOPR_RUN" '{"total_count":1,"jobs":[{"name":"test-matrix / linux cell","conclusion":"failure"}]}'
jobs 46878498738 '{"total_count":1,"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498738 in_progress pull_request "$SHA" 1104)]}"
run_guard "$TWOPR_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "two-PR branch must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR/cases/detail-$TWOPR_RUN.json"

# 47. A workflow file carrying a UTF-8 BOM still declares its run-level
#     group: the BOM must not hide the top-level concurrency key.
BOM_RUN=46878498605
detail "$BOM_RUN" "{\"id\":$BOM_RUN,\"workflow_id\":123456,\"name\":\"CI\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"pull_request\",\
\"path\":\".github/workflows/ci.yml\",\"pull_requests\":[{\"number\":1104}],\"status\":\"completed\"}"
jobs "$BOM_RUN" '{"total_count":1,"jobs":[{"name":"test-matrix / linux cell","conclusion":"failure"}]}'
jobs 46878498739 '{"total_count":1,"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498739 in_progress pull_request "$SHA" 1104)]}"
printf '\xef\xbb\xbfconcurrency:\n  group: pr-ci\n' \
  > "$TEMP_DIR/cases/wf-bom-body"
BOM_B64=$(base64 "$TEMP_DIR/cases/wf-bom-body" | tr -d '\n')
printf '{"content": "%s", "encoding": "base64"}' "$BOM_B64" \
  > "$TEMP_DIR/cases/workflow-file.json"
run_guard "$BOM_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "BOM must not hide the run-level group (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR/cases/detail-$BOM_RUN.json"

# 48. A matrix suffix with nested parentheses is still one caller group:
#     build (x86 (big)) and build (amd64 (small)) must collapse to build.
#     The workflow fixture resets first: case 47 left its BOM body behind.
wf 'name: CI Opt-In
on:
  pull_request:
    types: [synchronize, reopened, labeled]
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1-release
'
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"build (x86 (big)) / unit","conclusion":"failure"}]}'
jobs 46878498740 '{"total_count":1,"jobs":[{"name":"build (amd64 (small)) / unit","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498740 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "nested-paren suffix must collapse to the bare caller (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 49. A caller whose setup jobs completed but whose cells are not created
#     yet still holds its group: the pre-matrix window. The release retry
#     must wait, not cancel the cells the candidate is about to start.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-release / cell (rq)","conclusion":"failure"}]}'
jobs 46878498741 '{"total_count":2,"jobs":[{"name":"test-release / cache-jdks / cache-amd64 (8)","conclusion":"success","status":"completed"},{"name":"test-asan / cell (hs)","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498741 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "pre-matrix caller must still block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 50. A skipped cell does not prove the matrix materialised: a candidate
#     whose only visible asan cell is skipped (musl filtered out) may still
#     be about to create its glibc cells, so the caller still blocks.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-asan / cell (av)","conclusion":"failure"}]}'
jobs 46878498742 '{"total_count":2,"jobs":[{"name":"test-asan / test-linux-musl-amd64 (8, asan, regular)","conclusion":"skipped","status":"completed"},{"name":"test-release / cell (rq)","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498742 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "skipped-only cells must keep the caller pre-matrix (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 51. The pre-listing window: a just-started candidate lists only its
#     direct top-level job (fuzz running); the failed caller (release)
#     appears neither as a nested job nor as its bare not-admitted entry,
#     so its admission is unknown and the guard waits.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"test-release / cell (rq)","conclusion":"failure"}]}'
jobs 46878498743 '{"total_count":1,"jobs":[{"name":"fuzz","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498743 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "pre-listing window must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 52. A push-event run holds the branch-ref group (pr-ci_refs/heads/...);
#     a pull_request run of the same SHA holds the PR group (pr-ci_1104).
#     The push retry never shares the PR run's group, so the PR candidate
#     cannot block it — even when its jobs overlap.
PUSH_RUN=46878498606
detail "$PUSH_RUN" "{\"id\":$PUSH_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"push\",\
\"path\":\".github/workflows/ci.yml\",\"status\":\"completed\"}"
jobs "$PUSH_RUN" '{"total_count":1,"jobs":[{"name":"test-matrix / linux cell","conclusion":"failure"}]}'
jobs 46878498744 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498744 in_progress pull_request "$SHA" 1104)]}"
wf 'name: CI Run
concurrency:
  group: pr-ci_refs/heads/prof-16995
'
run_guard "$PUSH_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "push-run retry must ignore same-SHA PR candidates (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR/cases/detail-$PUSH_RUN.json"

wf 'name: CI Opt-In
on:
  pull_request:
    types: [synchronize, reopened, labeled]
jobs:
  test-release:
    concurrency:
      group: pr-ci-optin-1-release
'

# 53. Every pull_request* event shares the PR-scoped group: a
#     pull_request_target candidate of the same PR blocks the retry.
jobs 46878498745 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498745 in_progress pull_request_target "$SHA" 1104)]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "pull_request_target candidate must share the PR scope (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 54. A candidate whose fuzz finished (bare success) proves the fuzz
#     caller released: a failed fuzz run may retry while another opt-in
#     caller still runs in the candidate.
jobs "$FAILED_RUN" '{"total_count":1,"jobs":[{"name":"fuzz","conclusion":"failure"}]}'
jobs 46878498746 '{"total_count":2,"jobs":[{"name":"fuzz","conclusion":"success","status":"completed"},{"name":"test-release / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498746 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "completed fuzz must not block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 55. A manual dispatch run keys on the branch ref, the same group as a
#     push run: a queued dispatch candidate of the same branch and SHA
#     blocks the push retry.
DISPATCH_RUN=46878498607
detail "$DISPATCH_RUN" "{\"id\":$DISPATCH_RUN,\"workflow_id\":123456,\"name\":\"CI Run\",\
\"head_branch\":\"$BRANCH\",\"head_sha\":\"$SHA\",\"event\":\"push\",\
\"path\":\".github/workflows/ci.yml\",\"status\":\"completed\"}"
jobs "$DISPATCH_RUN" '{"total_count":1,"jobs":[{"name":"test-matrix / linux cell","conclusion":"failure"}]}'
jobs 46878498747 "$OVERLAP_JOBS"
list "{\"workflow_runs\":[$(run_json 46878498747 queued workflow_dispatch "$SHA")]}"
run_guard "$DISPATCH_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "dispatch candidate must share the push-run group (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR/cases/detail-$DISPATCH_RUN.json"

# 56. An active replacement can sit beyond the first listing page: the
#     guard follows pages, so the run still blocks the retry.
jobs "$FAILED_RUN" "$FAILED_JOBS"
printf '%s' '{"total_count":1,"workflow_runs":[]}' > "$TEMP_DIR/cases/list-p1.json"
printf '%s' "{\"total_count\":1,\"workflow_runs\":[$(run_json 46878498748 in_progress pull_request "$SHA" 1104)]}" > "$TEMP_DIR/cases/list-p2.json"
jobs 46878498748 "$OVERLAP_JOBS"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "replacement on a later listing page must block the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR/cases/list-p1.json" "$TEMP_DIR/cases/list-p2.json"

# 57. A listing without total_count cannot prove it is complete: the
#     set of replacements is unknown and the guard waits.
list_raw "{\"workflow_runs\":[]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "listing without total_count must fail safe to wait (rc=$GUARD_RC out=$GUARD_OUT)"; fi

# 58. The listing page cap is ten: a candidate that completes exactly at
#     page ten is read whole; a lower cap would make it unknown and wait.
for pg in 1 2 3 4 5 6 7 8 9; do
  python3 - "$TEMP_DIR/cases/list-p$pg.json" <<'PY'
import json, sys
runs = [{"id": 100000 + i, "status": "completed", "event": "pull_request",
         "head_sha": "x", "pull_requests": [{"number": 1104}]} for i in range(10)]
json.dump({"total_count": 91, "workflow_runs": runs}, open(sys.argv[1], "w"))
PY
done
printf '%s' "{\"total_count\":91,\"workflow_runs\":[$(run_json 46878498749 in_progress pull_request "$SHA" 1104)]}" > "$TEMP_DIR/cases/list-p10.json"
jobs 46878498749 '{"total_count":2,"jobs":[{"name":"other-caller / cell","conclusion":null,"status":"in_progress"},{"name":"test-matrix","conclusion":"skipped","status":"completed"}]}'
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "page-ten listing completion must be read whole (rc=$GUARD_RC out=$GUARD_OUT)"; fi
rm -f "$TEMP_DIR"/cases/list-p*.json

# 59. A discharged-looking caller still blocks while a cell family it
#     carried has no entry: the missing family's cells may be about to
#     start, and cell creation is a scheduling detail, not a guarantee.
jobs "$FAILED_RUN" '{"total_count":2,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":"failure"},{"name":"test-release / musl-cell (8, musl)","conclusion":"skipped"}]}'
jobs 46878498750 '{"total_count":3,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":"success","status":"completed"},{"name":"test-release / cache-jdks","conclusion":"success","status":"completed"},{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498750 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "absent cell family must keep the caller blocking (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 60. Any entry of the family — skipped included — proves it
#     materialised: the caller discharges once every family is listed.
jobs "$FAILED_RUN" '{"total_count":2,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":"failure"},{"name":"test-release / musl-cell (8, musl)","conclusion":"skipped"}]}'
jobs 46878498751 '{"total_count":3,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":"success","status":"completed"},{"name":"test-release / musl-cell (8, musl)","conclusion":"skipped","status":"completed"},{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498751 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "skipped family entry must discharge the caller (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 61. Families come from two-segment cells only: a failed nested setup
#     job (three segments) names no family, so a fully-listed candidate
#     discharges and the retry proceeds.
jobs "$FAILED_RUN" '{"total_count":2,"jobs":[{"name":"test-asan / glibc-cell (8)","conclusion":"failure"},{"name":"test-asan / cache-jdks / cache-amd64 (8)","conclusion":"failure"}]}'
jobs 46878498752 '{"total_count":3,"jobs":[{"name":"test-asan / glibc-cell (8)","conclusion":"success","status":"completed"},{"name":"test-asan / musl-cell (8, musl)","conclusion":"skipped","status":"completed"},{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498752 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "three-segment setup jobs must not name a family (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 62. A caller that succeeded throughout the failed run is never
#     re-executed by rerun --failed, so its missing cell families in a
#     candidate (a Release-only run still materialising its musl cells)
#     must not delay the retry of the caller that did fail.
jobs "$FAILED_RUN" '{"total_count":3,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":"success"},{"name":"test-release / musl-cell (8, musl)","conclusion":"success"},{"name":"test-asan / glibc-cell (8)","conclusion":"failure"}]}'
jobs 46878498753 '{"total_count":2,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":null,"status":"in_progress"},{"name":"test-asan","conclusion":"skipped","status":"completed"}]}'
list "{\"workflow_runs\":[$(run_json 46878498753 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "a succeeded caller's absent families must not delay the retry (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 63. The restriction keeps its teeth: while a family of a caller the
#     rerun re-executes is missing from the candidate, the guard still
#     waits — even with a succeeded caller's families fully absent there.
jobs "$FAILED_RUN" '{"total_count":4,"jobs":[{"name":"test-release / glibc-cell (8)","conclusion":"success"},{"name":"test-release / musl-cell (8, musl)","conclusion":"success"},{"name":"test-asan / glibc-cell (8)","conclusion":"failure"},{"name":"test-asan / musl-cell (8, musl)","conclusion":"skipped"}]}'
jobs 46878498754 '{"total_count":2,"jobs":[{"name":"test-asan / glibc-cell (8)","conclusion":"success","status":"completed"},{"name":"other-caller / cell","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498754 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == wait:* ]]; then pass; else
  fail "a missing family of the retried caller must still block (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 64. A caller whose every job was skipped (label-gated throughout the
#     failed run) names no families: a candidate running that caller
#     pre-matrix must not delay the retry of the caller that failed.
jobs "$FAILED_RUN" '{"total_count":3,"jobs":[{"name":"test-asan / glibc-cell (8)","conclusion":"failure"},{"name":"test-release / glibc-cell (8)","conclusion":"skipped"},{"name":"test-release / musl-cell (8, musl)","conclusion":"skipped"}]}'
jobs 46878498755 '{"total_count":2,"jobs":[{"name":"test-asan / glibc-cell (8)","conclusion":"success","status":"completed"},{"name":"test-release / glibc-cell (8)","conclusion":null,"status":"in_progress"}]}'
list "{\"workflow_runs\":[$(run_json 46878498755 in_progress pull_request "$SHA")]}"
run_guard "$FAILED_RUN"
if [ $GUARD_RC -eq 0 ] && [[ "$GUARD_OUT" == retry:* ]]; then pass; else
  fail "an all-skipped caller must name no families (rc=$GUARD_RC out=$GUARD_OUT)"; fi
jobs "$FAILED_RUN" "$FAILED_JOBS"

# 65. A stalled gh call times out into the error path (exit 1, reason on
#     stderr) instead of blocking the watcher. A copy with a 1s deadline
#     keeps the case fast; the sed must match the real constant.
SLOW_GUARD="$TEMP_DIR/utils/slow-guard.py"
sed 's/^GH_TIMEOUT_SECONDS = 60$/GH_TIMEOUT_SECONDS = 1/' "$GUARD" > "$SLOW_GUARD"
printf '#!/bin/bash\nsleep 10\n' > "$TEMP_DIR/bin/gh-stall"
chmod +x "$TEMP_DIR/bin/gh-stall"
START=$SECONDS
GH="$TEMP_DIR/bin/gh-stall" python3 "$SLOW_GUARD" --run "$FAILED_RUN" \
  --repo datadog/java-profiler >/dev/null 2>"$TEMP_DIR/err"
GUARD_RC=$?
if grep -q '^GH_TIMEOUT_SECONDS = 1$' "$SLOW_GUARD" && [ $GUARD_RC -eq 1 ] \
    && grep -q "timed out after 1s" "$TEMP_DIR/err" && [ $((SECONDS - START)) -lt 8 ]; then pass; else
  fail "a stalled gh call must time out into exit 1 (rc=$GUARD_RC err=$(cat "$TEMP_DIR/err"))"; fi

wf_default_on

echo "babysit-retry-guard: $((TESTS - FAILED))/$TESTS passed"
[ $FAILED -eq 0 ]
