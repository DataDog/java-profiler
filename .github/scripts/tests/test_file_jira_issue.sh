#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Hermetic tests for .github/scripts/file-jira-issue.sh:
#   JQL exact-phrase construction and escaping, comment and skip dedupe paths,
#   ADF issue/comment payloads, CLI flags, and exit codes.
# Run with: .github/scripts/tests/test_file_jira_issue.sh

set -euo pipefail

ROOT=$(CDPATH='' cd -- "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
FILE_JIRA="$ROOT/.github/scripts/file-jira-issue.sh"
TEMP_DIR=$(mktemp -d)
TESTS=0

# Never hit the network: block other network tools and serve curl from a stub.
export GIT_ALLOW_PROTOCOL=file
NETWORK_GUARD_BIN="$TEMP_DIR/network-guard-bin"
STUB_BIN="$TEMP_DIR/stub-bin"
mkdir -p "$NETWORK_GUARD_BIN" "$STUB_BIN"
for command in gh ssh scp wget; do
  printf '%s\n' \
    '#!/usr/bin/env bash' \
    "echo \"network command blocked by hermetic test: \${0##*/}\" >&2" \
    'exit 97' > "$NETWORK_GUARD_BIN/$command"
  chmod +x "$NETWORK_GUARD_BIN/$command"
done

CURL_LOG="$TEMP_DIR/curl.log"
CURL_ARGS_LOG="$TEMP_DIR/curl-args.log"

cat > "$STUB_BIN/curl" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
printf '%s\n' "$*" >> "$CURL_ARGS_LOG"
url="" method="" data=""
while [ $# -gt 0 ]; do
  case "$1" in
    -X) method="$2"; shift ;;
    --data) data="$2"; shift ;;
    -u|-H|--connect-timeout|--max-time) shift ;;
    http://*|https://*) url="$1" ;;
  esac
  shift
done
[ -z "$method" ] && { [ -n "$data" ] && method=POST || method=GET; }
compact=""
[ -n "$data" ] && compact=$(jq -c . <<<"$data")
printf '%s %s %s\n' "$method" "$url" "$compact" >> "$CURL_LOG"

case "$url" in
  */rest/api/3/search/jql)
    [ "${FAKE_SEARCH_FAIL:-0}" = 1 ] && exit 22
    if [ -n "${FAKE_SEARCH_RAW+x}" ]; then
      printf '%s\n' "$FAKE_SEARCH_RAW"
      exit 0
    fi
    echo '{"issues":[]}'
    exit 0 ;;
  */rest/api/3/issue/*/comment)
    [ "${FAKE_COMMENT_FAIL:-0}" = 1 ] && exit 22
    echo '{}'
    exit 0 ;;
  */rest/api/3/issue)
    [ "${FAKE_CREATE_FAIL:-0}" = 1 ] && exit 22
    printf '{"key":"%s"}\n' "${FAKE_CREATE_KEY:-PROF-9001}"
    exit 0 ;;
  *)
    echo "unexpected curl URL: $url" >&2
    exit 90 ;;
esac
EOF
chmod +x "$STUB_BIN/curl"

PATH="$STUB_BIN:$NETWORK_GUARD_BIN:$PATH"
export PATH CURL_LOG CURL_ARGS_LOG

cleanup() {
  rm -rf "$TEMP_DIR"
}
trap cleanup EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

pass() {
  TESTS=$((TESTS + 1))
}

assert_eq() {
  if [ "$1" != "$2" ]; then
    fail "$3: expected '$1', got '$2'"
  fi
  pass
}

assert_contains() {
  case "$1" in
    *"$2"*) pass ;;
    *) fail "$3: '$1' does not contain '$2'" ;;
  esac
}

assert_not_contains() {
  case "$1" in
    *"$2"*) fail "$3: '$1' unexpectedly contains '$2'" ;;
    *) pass ;;
  esac
}

reset_stub() {
  : > "$CURL_LOG"
  : > "$CURL_ARGS_LOG"
  rm -f "$TEMP_DIR/status" "$TEMP_DIR/jira.out" "$TEMP_DIR/jira.err" "$TEMP_DIR/jira.rc"
  unset FAKE_SEARCH_FAIL FAKE_SEARCH_RAW FAKE_COMMENT_FAIL FAKE_CREATE_FAIL FAKE_CREATE_KEY JIRA_PROJECT
  export ATLASSIAN_BASE_URL="https://jira.example.invalid"
  export ATLASSIAN_USER_EMAIL="bot@example.invalid"
  export ATLASSIAN_API_TOKEN="secret-token"
}

run_file_jira() {
  local rc=0
  ( set +e; "$FILE_JIRA" "$@" 2>"$TEMP_DIR/jira.err" ) >"$TEMP_DIR/jira.out" || rc=$?
  echo "$rc" > "$TEMP_DIR/jira.rc"
}

last_payload() {
  grep "$1" "$CURL_LOG" | tail -n 1 | cut -d ' ' -f 3-
}

BODY_FILE="$TEMP_DIR/body.txt"
printf 'First paragraph line.\n\nSecond paragraph line.\n' > "$BODY_FILE"

# --- JQL construction & escaping ---------------------------------------------

# 1. Default comment-mode JQL (exact phrase, default project, no statusCategory)
reset_stub
run_file_jira --summary "Nightly cert failed on abc1234" --body-file "$BODY_FILE"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "plain creation succeeds"
assert_eq "PROF-9001" "$(cat "$TEMP_DIR/jira.out")" "prints created key"
SEARCH_PAYLOAD=$(last_payload '/rest/api/3/search/jql ')
assert_eq 'project = PROF AND summary ~ "\"Nightly cert failed on abc1234\"" AND resolution = Unresolved' \
  "$(jq -r '.jql' <<<"$SEARCH_PAYLOAD")" "comment-mode exact-phrase JQL"
assert_eq "1" "$(jq -r '.maxResults' <<<"$SEARCH_PAYLOAD")" "comment-mode maxResults is 1"
assert_eq '["key"]' "$(jq -c '.fields' <<<"$SEARCH_PAYLOAD")" "comment-mode requests only key"

# 2. Skip-mode JQL adds statusCategory != Done and fetches summary for exact filter
reset_stub
run_file_jira --summary "Stale pin" --body-file "$BODY_FILE" --on-duplicate skip
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "skip-mode creation succeeds"
SEARCH_PAYLOAD=$(last_payload '/rest/api/3/search/jql ')
assert_eq 'project = PROF AND summary ~ "\"Stale pin\"" AND resolution = Unresolved AND statusCategory != Done' \
  "$(jq -r '.jql' <<<"$SEARCH_PAYLOAD")" "skip-mode JQL excludes Done statusCategory"
assert_eq "100" "$(jq -r '.maxResults' <<<"$SEARCH_PAYLOAD")" "skip-mode maxResults is 100"
assert_eq '["key","summary"]' "$(jq -c '.fields' <<<"$SEARCH_PAYLOAD")" "skip-mode requests key and summary"

# 3. Quote and backslash escaping survives JQL string + Lucene phrase layers
reset_stub
TRICKY_SUMMARY='a "quoted" \ path \" end'
run_file_jira --summary "$TRICKY_SUMMARY" --body-file "$BODY_FILE"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "summary with quotes and backslashes succeeds"
SEARCH_PAYLOAD=$(last_payload '/rest/api/3/search/jql ')
assert_eq 'project = PROF AND summary ~ "\"a \\\"quoted\\\" \\\\ path \\\\\\\" end\"" AND resolution = Unresolved' \
  "$(jq -r '.jql' <<<"$SEARCH_PAYLOAD")" "quotes and backslashes are double-escaped for JQL + Lucene"

# 4. Custom JIRA_PROJECT and trailing slash on ATLASSIAN_BASE_URL
reset_stub
export JIRA_PROJECT="CUSTOM"
export ATLASSIAN_BASE_URL="https://jira.example.invalid/"
run_file_jira --summary "proj check" --body-file "$BODY_FILE"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "custom project and trailing slash succeed"
assert_contains "$(jq -r '.jql' <<<"$(last_payload '/rest/api/3/search/jql ')")" "project = CUSTOM AND " "JQL uses JIRA_PROJECT"
assert_eq "CUSTOM" "$(jq -r '.fields.project.key' <<<"$(last_payload '/rest/api/3/issue ')")" "issue payload uses JIRA_PROJECT"
assert_not_contains "$(cat "$CURL_LOG")" "//rest/api/3" "trailing slash is stripped from base URL"

# --- Issue creation payload & HTTP contract ----------------------------------

# 5. Default payload: ADF paragraph splitting, default priority, empty labels, no components
reset_stub
run_file_jira --summary "adf check" --body-file "$BODY_FILE" --status-file "$TEMP_DIR/status"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "default creation succeeds"
assert_eq "created" "$(cat "$TEMP_DIR/status")" "--status-file reports created"
ISSUE_PAYLOAD=$(last_payload '/rest/api/3/issue ')
assert_eq "High" "$(jq -r '.fields.priority.name' <<<"$ISSUE_PAYLOAD")" "default priority is High"
assert_eq "Task" "$(jq -r '.fields.issuetype.name' <<<"$ISSUE_PAYLOAD")" "issuetype is Task"
assert_eq "[]" "$(jq -c '.fields.labels' <<<"$ISSUE_PAYLOAD")" "omitted --label yields empty array"
assert_eq "false" "$(jq '.fields | has("components")' <<<"$ISSUE_PAYLOAD")" "omitted --component omits field"
assert_eq "doc" "$(jq -r '.fields.description.type' <<<"$ISSUE_PAYLOAD")" "description is ADF doc"
assert_eq "2" "$(jq '.fields.description.content | length' <<<"$ISSUE_PAYLOAD")" "blank line splits ADF paragraphs"
assert_eq "First paragraph line." "$(jq -r '.fields.description.content[0].content[0].text' <<<"$ISSUE_PAYLOAD")" "first ADF paragraph text"
assert_eq "Second paragraph line." "$(jq -r '.fields.description.content[1].content[0].text' <<<"$ISSUE_PAYLOAD")" "second ADF paragraph text"
CURL_ARGS=$(cat "$CURL_ARGS_LOG")
assert_contains "$CURL_ARGS" "--connect-timeout 15 --max-time 60" "curl requests are time-bounded"
assert_contains "$CURL_ARGS" "-u bot@example.invalid:secret-token" "curl passes basic auth credentials"
assert_contains "$CURL_ARGS" "Content-Type: application/json" "curl sends JSON content type"

# 6. Custom --priority, repeatable --label, repeatable --component
reset_stub
run_file_jira --summary "full opts" --body-file "$BODY_FILE" \
  --priority Critical --label alpha --label beta --component comp-a --component comp-b
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "full options creation succeeds"
ISSUE_PAYLOAD=$(last_payload '/rest/api/3/issue ')
assert_eq "Critical" "$(jq -r '.fields.priority.name' <<<"$ISSUE_PAYLOAD")" "custom priority is applied"
assert_eq '["alpha","beta"]' "$(jq -c '.fields.labels' <<<"$ISSUE_PAYLOAD")" "--label is repeatable"
assert_eq '[{"name":"comp-a"},{"name":"comp-b"}]' "$(jq -c '.fields.components' <<<"$ISSUE_PAYLOAD")" "--component is repeatable"

# --- Dedupe paths: comment mode (default) ------------------------------------

# 7. Dedupe via .issues[0].key comments on existing ticket and does not create
reset_stub
export FAKE_SEARCH_RAW='{"issues":[{"key":"PROF-5"}]}'
run_file_jira --summary "dup alert" --body-file "$BODY_FILE" --status-file "$TEMP_DIR/status"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "comment dedupe exits 0"
assert_eq "PROF-5" "$(cat "$TEMP_DIR/jira.out")" "comment dedupe prints existing key"
assert_eq "existing" "$(cat "$TEMP_DIR/status")" "--status-file reports existing on comment dedupe"
assert_contains "$(cat "$CURL_LOG")" "POST https://jira.example.invalid/rest/api/3/issue/PROF-5/comment " "posts comment to existing issue"
assert_not_contains "$(cat "$CURL_LOG")" "POST https://jira.example.invalid/rest/api/3/issue " "does not create duplicate issue"
COMMENT_TEXT=$(jq -r '.body.content[0].content[0].text' <<<"$(last_payload '/issue/PROF-5/comment ')")
assert_contains "$COMMENT_TEXT" "Recurring failure. Details:" "comment carries recurring-failure prefix"
assert_contains "$COMMENT_TEXT" "First paragraph line." "comment carries body text"

# 8. Dedupe via .issueKeys[0] fallback in comment mode
reset_stub
export FAKE_SEARCH_RAW='{"issueKeys":["PROF-7"]}'
run_file_jira --summary "dup keys" --body-file "$BODY_FILE" --status-file "$TEMP_DIR/status"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "issueKeys comment dedupe exits 0"
assert_eq "PROF-7" "$(cat "$TEMP_DIR/jira.out")" "issueKeys comment dedupe prints existing key"
assert_eq "existing" "$(cat "$TEMP_DIR/status")" "--status-file reports existing on issueKeys dedupe"
assert_contains "$(cat "$CURL_LOG")" "POST https://jira.example.invalid/rest/api/3/issue/PROF-7/comment " "comments on issueKeys hit"
assert_not_contains "$(cat "$CURL_LOG")" "POST https://jira.example.invalid/rest/api/3/issue " "does not create new issue on issueKeys hit"

# 9. Search failure in comment mode warns and falls back to creating a new issue
reset_stub
export FAKE_SEARCH_FAIL=1
run_file_jira --summary "search down" --body-file "$BODY_FILE" --status-file "$TEMP_DIR/status"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "comment mode falls back to create on search failure"
assert_eq "PROF-9001" "$(cat "$TEMP_DIR/jira.out")" "comment mode prints newly created key on search failure"
assert_eq "created" "$(cat "$TEMP_DIR/status")" "--status-file reports created on search-failure fallback"
assert_contains "$(cat "$TEMP_DIR/jira.err")" "WARNING: dedupe lookup failed; creating a new issue" "comment mode warns on search failure"
assert_contains "$(cat "$CURL_LOG")" "POST https://jira.example.invalid/rest/api/3/issue " "creates issue after search failure"

# --- Dedupe paths: --on-duplicate skip ---------------------------------------

# 10. Exact match (case-insensitive) skips comment and issue creation
reset_stub
export FAKE_SEARCH_RAW='{"issues":[{"key":"PROF-5","fields":{"summary":"Dup Alert"}}]}'
run_file_jira --summary "dup alert" --body-file "$BODY_FILE" --on-duplicate skip --status-file "$TEMP_DIR/status"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "skip exact match exits 0"
assert_eq "PROF-5" "$(cat "$TEMP_DIR/jira.out")" "skip prints existing key"
assert_eq "existing" "$(cat "$TEMP_DIR/status")" "skip writes existing to status file"
assert_not_contains "$(cat "$CURL_LOG")" "/comment" "skip does not post a comment"
assert_not_contains "$(cat "$CURL_LOG")" "/rest/api/3/issue " "skip does not create an issue"

# 11. Longer phrase hit plus exact hit -> dedupes onto exact hit only
reset_stub
export FAKE_SEARCH_RAW='{"issues":[{"key":"PROF-10","fields":{"summary":"Stale pin build-4521"}},{"key":"PROF-11","fields":{"summary":"Stale pin"}}]}'
run_file_jira --summary "Stale pin" --body-file "$BODY_FILE" --on-duplicate skip
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "skip selects exact match among phrase hits"
assert_eq "PROF-11" "$(cat "$TEMP_DIR/jira.out")" "skip prints the exact-summary key"
assert_not_contains "$(cat "$CURL_LOG")" "/rest/api/3/issue " "skip does not create an issue when exact match exists"

# 12. Only longer phrase hits -> notices and files new issue
reset_stub
export FAKE_SEARCH_RAW='{"issues":[{"key":"PROF-10","fields":{"summary":"Stale pin build-4521"}}]}'
run_file_jira --summary "Stale pin" --body-file "$BODY_FILE" --on-duplicate skip --status-file "$TEMP_DIR/status"
assert_eq "0" "$(cat "$TEMP_DIR/jira.rc")" "skip files new when only longer summaries match"
assert_eq "PROF-9001" "$(cat "$TEMP_DIR/jira.out")" "skip prints created key when only longer summaries match"
assert_eq "created" "$(cat "$TEMP_DIR/status")" "--status-file reports created over longer phrase hit"
assert_contains "$(cat "$TEMP_DIR/jira.err")" "none with the exact summary" "longer-only match logs notice"
assert_contains "$(cat "$CURL_LOG")" "POST https://jira.example.invalid/rest/api/3/issue " "creates issue when no exact summary matches"

# 13. Unverifiable skip lookup: issueKeys without summaries -> exit 1, files nothing
reset_stub
export FAKE_SEARCH_RAW='{"issueKeys":["PROF-12"]}'
run_file_jira --summary "fresh" --body-file "$BODY_FILE" --on-duplicate skip --status-file "$TEMP_DIR/status"
assert_eq "1" "$(cat "$TEMP_DIR/jira.rc")" "skip fails on issueKeys without summaries"
assert_contains "$(cat "$TEMP_DIR/jira.err")" "issue keys without summaries" "skip explains issueKeys failure"
assert_not_contains "$(cat "$CURL_LOG")" "/rest/api/3/issue " "no issue POST on issueKeys response"
assert_eq "0" "$([ -e "$TEMP_DIR/status" ] && echo 1 || echo 0)" "status file not written on skip failure"

# 14. Unverifiable skip lookup: non-JSON and non-object JSON -> exit 1, files nothing
for raw in '<html>gateway timeout</html>' '[]'; do
  reset_stub
  export FAKE_SEARCH_RAW="$raw"
  run_file_jira --summary "fresh" --body-file "$BODY_FILE" --on-duplicate skip
  assert_eq "1" "$(cat "$TEMP_DIR/jira.rc")" "skip fails on unexpected search response ($raw)"
  assert_contains "$(cat "$TEMP_DIR/jira.err")" "unexpected response" "skip reports unexpected response ($raw)"
  assert_not_contains "$(cat "$CURL_LOG")" "/rest/api/3/issue " "no issue POST on unexpected response ($raw)"
done

# 15. Search curl failure in skip mode -> exit 1, files nothing
reset_stub
export FAKE_SEARCH_FAIL=1
run_file_jira --summary "fresh" --body-file "$BODY_FILE" --on-duplicate skip
assert_eq "1" "$(cat "$TEMP_DIR/jira.rc")" "skip fails when search curl fails"
assert_contains "$(cat "$TEMP_DIR/jira.err")" "dedupe lookup failed" "skip reports search failure"
assert_not_contains "$(cat "$CURL_LOG")" "/rest/api/3/issue " "no issue POST after failed skip search"

# --- CLI & environment validation --------------------------------------------

# 16. Usage errors -> exit 2, no network calls
reset_stub
run_file_jira --body-file "$BODY_FILE"
assert_eq "2" "$(cat "$TEMP_DIR/jira.rc")" "missing --summary exits 2"
run_file_jira --summary "x"
assert_eq "2" "$(cat "$TEMP_DIR/jira.rc")" "missing --body-file exits 2"
run_file_jira --summary "x" --body-file "$BODY_FILE" --bogus
assert_eq "2" "$(cat "$TEMP_DIR/jira.rc")" "unknown argument exits 2"
run_file_jira --summary "x" --body-file "$BODY_FILE" --on-duplicate bogus
assert_eq "2" "$(cat "$TEMP_DIR/jira.rc")" "invalid --on-duplicate exits 2"
assert_eq "" "$(cat "$CURL_LOG")" "usage errors make zero curl calls"

# 17. Missing body file -> exit 1, no network calls
reset_stub
run_file_jira --summary "x" --body-file "$TEMP_DIR/does-not-exist.txt"
assert_eq "1" "$(cat "$TEMP_DIR/jira.rc")" "missing body file exits 1"
assert_contains "$(cat "$TEMP_DIR/jira.err")" "body file not found" "missing body file explains error"
assert_eq "" "$(cat "$CURL_LOG")" "missing body file makes zero curl calls"

# 18. Missing each required credential env var individually -> exit 3, no curl calls
for var in ATLASSIAN_BASE_URL ATLASSIAN_USER_EMAIL ATLASSIAN_API_TOKEN; do
  reset_stub
  rc=0
  ( set +e; env -u "$var" "$FILE_JIRA" --summary "x" --body-file "$BODY_FILE" \
    >"$TEMP_DIR/jira.out" 2>"$TEMP_DIR/jira.err"; exit $? ) || rc=$?
  assert_eq "3" "$rc" "missing $var exits 3"
  assert_contains "$(cat "$TEMP_DIR/jira.err")" "$var is not set" "missing $var names the variable"
  assert_eq "" "$(cat "$CURL_LOG")" "missing $var makes zero curl calls"
done

echo "PASS: $TESTS assertions"
