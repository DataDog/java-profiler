#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Hermetic tests for utils/backport-pr.sh label filtering.
# Run with: utils/tests/test_backport_pr.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BACKPORT="$SCRIPT_DIR/../backport-pr.sh"
TMPDIR_ROOT=$(mktemp -d)
trap 'rm -rf "$TMPDIR_ROOT"' EXIT

TESTS=0
FAILED=0

setup_repo() {
  local work=$1
  mkdir -p "$work/origin.git" "$work/repo" "$work/bin"
  git init --bare --quiet "$work/origin.git"
  git -C "$work/origin.git" config core.hooksPath /dev/null
  git -C "$work/repo" init --quiet -b main
  git -C "$work/repo" config core.hooksPath /dev/null
  git -C "$work/repo" config user.name "Test User"
  git -C "$work/repo" config user.email "test@example.com"
  git -C "$work/repo" config commit.gpgsign false
  git -C "$work/repo" remote add origin "$work/origin.git"

  echo "base" > "$work/repo/file.txt"
  git -C "$work/repo" add file.txt
  git -C "$work/repo" commit --quiet -m "initial"
  git -C "$work/repo" push --quiet -u origin main

  git -C "$work/repo" checkout --quiet -b release/1.0._
  git -C "$work/repo" push --quiet -u origin release/1.0._

  git -C "$work/repo" checkout --quiet main
  echo "fix" > "$work/repo/fix.txt"
  git -C "$work/repo" add fix.txt
  git -C "$work/repo" commit --quiet -m "fix commit"
  git -C "$work/repo" push --quiet origin main
}

write_gh_stub() {
  local bin=$1 pr_json=$2 log_file=$3
  cat > "$bin/gh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
if [ "\$1" = "--version" ]; then
  echo "gh version 2.0.0"
  exit 0
fi
if [ "\$1" = "auth" ] && [ "\$2" = "status" ]; then
  exit 0
fi
if [ "\$1" = "pr" ] && [ "\$2" = "view" ]; then
  cat "$pr_json"
  exit 0
fi
if [ "\$1" = "pr" ] && [ "\$2" = "create" ]; then
  printf '%s\n' "\$@" > "$log_file"
  echo "https://github.com/DataDog/java-profiler/pull/9999"
  exit 0
fi
if [ "\$1" = "pr" ] && [ "\$2" = "comment" ]; then
  exit 0
fi
echo "unexpected gh invocation: \$*" >&2
exit 1
EOF
  chmod +x "$bin/gh"
}

assert_eq() {
  local name=$1 actual=$2 expected=$3
  TESTS=$((TESTS + 1))
  if [ "$actual" != "$expected" ]; then
    FAILED=$((FAILED + 1))
    echo "FAIL: $name: got '$actual', want '$expected'" >&2
  fi
}

# Case 1: mixed labels — strips human_review:* and retired AI labels, keeps others
W1="$TMPDIR_ROOT/case1"
setup_repo "$W1"
COMMIT1=$(git -C "$W1/repo" rev-parse HEAD)
cat > "$W1/pr.json" <<EOF
{
  "state": "MERGED",
  "title": "Fix something",
  "labels": [
    {"name": "bug"},
    {"name": "human_review:recommended"},
    {"name": "human_review:waived"},
    {"name": "AI"},
    {"name": "AI: Author Signed-off"},
    {"name": "test:asan"}
  ],
  "commits": [{"oid": "$COMMIT1"}],
  "mergeCommit": null
}
EOF
write_gh_stub "$W1/bin" "$W1/pr.json" "$W1/create.args"
(cd "$W1/repo" && PATH="$W1/bin:$PATH" USER="tester" bash "$BACKPORT" 1.0._ 42 >/dev/null)
PASSED_LABELS=$(awk '$0=="--label"{getline; print}' "$W1/create.args")
assert_eq "filters review and retired AI labels on create" "$PASSED_LABELS" "bug,test:asan"

# Case 2: only review/AI labels (mixed case) — omits --label completely
W2="$TMPDIR_ROOT/case2"
setup_repo "$W2"
COMMIT2=$(git -C "$W2/repo" rev-parse HEAD)
cat > "$W2/pr.json" <<EOF
{
  "state": "MERGED",
  "title": "Only review labels",
  "labels": [
    {"name": "Human_Review:Mandatory"},
    {"name": "human_review:author"},
    {"name": "ai"},
    {"name": "ai: author signed-off"}
  ],
  "commits": [{"oid": "$COMMIT2"}],
  "mergeCommit": null
}
EOF
write_gh_stub "$W2/bin" "$W2/pr.json" "$W2/create.args"
(cd "$W2/repo" && PATH="$W2/bin:$PATH" USER="tester" bash "$BACKPORT" 1.0._ 43 >/dev/null)
CREATE2_CALLED=0
[ -f "$W2/create.args" ] && CREATE2_CALLED=1
assert_eq "all-filtered case still invokes gh pr create" "$CREATE2_CALLED" "1"
HAS_LABEL_FLAG=0
if [ -f "$W2/create.args" ] && grep -qx -- "--label" "$W2/create.args"; then
  HAS_LABEL_FLAG=1
fi
assert_eq "omits --label when all source labels filtered out" "$HAS_LABEL_FLAG" "0"

# Case 3: dry-run displays filtered labels and does not call gh pr create
W3="$TMPDIR_ROOT/case3"
setup_repo "$W3"
COMMIT3=$(git -C "$W3/repo" rev-parse HEAD)
cat > "$W3/pr.json" <<EOF
{
  "state": "MERGED",
  "title": "Dry run test",
  "labels": [
    {"name": "human_review:recommended"},
    {"name": "human_review:waived"},
    {"name": "perf"}
  ],
  "commits": [{"oid": "$COMMIT3"}],
  "mergeCommit": null
}
EOF
write_gh_stub "$W3/bin" "$W3/pr.json" "$W3/create.args"
DRY_OUT=$(cd "$W3/repo" && PATH="$W3/bin:$PATH" USER="tester" bash "$BACKPORT" --dry-run 1.0._ 44)
DRY_LABELS=$(printf '%s\n' "$DRY_OUT" | sed -n 's/.*Labels:[[:space:]]*//p')
assert_eq "dry-run shows only filtered labels" "$DRY_LABELS" "perf"
CREATE_CALLED=0
[ -f "$W3/create.args" ] && CREATE_CALLED=1
assert_eq "dry-run does not call gh pr create" "$CREATE_CALLED" "0"

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
