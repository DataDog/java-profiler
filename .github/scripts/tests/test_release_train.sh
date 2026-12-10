#!/usr/bin/env bash

set -euo pipefail

# Copyright 2026, Datadog, Inc

# Hermetic tests for the release-train scripts:
#   .github/scripts/certify.sh                — note creation, idempotency
#   .github/scripts/pick-release-candidate.sh — candidate selection rules
#   .github/scripts/bump-ddtrace.sh           — dd-trace-java bump & edge paths
# Run with: .github/scripts/tests/test_release_train.sh

ROOT=$(CDPATH='' cd -- "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
CERTIFY="$ROOT/.github/scripts/certify.sh"
PICK="$ROOT/.github/scripts/pick-release-candidate.sh"
TEMP_DIR=$(mktemp -d)
TESTS=0

# This suite must never mutate GitHub or any other network remote. Restrict Git
# to filesystem transports, isolate Git and stub config from the caller's
# environment, and shadow every network-capable command.
mkdir -p "$TEMP_DIR/home"
export HOME="$TEMP_DIR/home"
export GIT_ALLOW_PROTOCOL=file
export GIT_CONFIG_GLOBAL=/dev/null
export GIT_CONFIG_NOSYSTEM=1
unset GIT_CONFIG_COUNT GIT_CONFIG_PARAMETERS GIT_CONFIG \
  GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_OBJECT_DIRECTORY \
  GIT_ALTERNATE_OBJECT_DIRECTORIES GIT_COMMON_DIR \
  GIT_AUTHOR_NAME GIT_AUTHOR_EMAIL GIT_AUTHOR_DATE \
  GIT_COMMITTER_NAME GIT_COMMITTER_EMAIL GIT_COMMITTER_DATE \
  GIT_TEMPLATE_DIR GIT_SSH GIT_SSH_COMMAND GIT_ASKPASS \
  GH_PR_LIST_FAIL GH_EXISTING_PR DDTRACE_GH_TOKEN GH_TOKEN GITHUB_TOKEN
NETWORK_GUARD_BIN="$TEMP_DIR/network-guard-bin"
mkdir "$NETWORK_GUARD_BIN"
for command in gh ssh scp curl wget; do
  printf '%s\n' \
    '#!/usr/bin/env bash' \
    "echo \"network command blocked by hermetic release train test: \${0##*/}\" >&2" \
    'exit 97' > "$NETWORK_GUARD_BIN/$command"
  chmod +x "$NETWORK_GUARD_BIN/$command"
done
PATH="$NETWORK_GUARD_BIN:$PATH"
export PATH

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

assert_ne() {
  if [ "$1" = "$2" ]; then
    fail "$3: expected value different from '$1'"
  fi
  pass
}

# --- Fixture -----------------------------------------------------------------

ORIGIN="$TEMP_DIR/origin.git"
CLONE="$TEMP_DIR/clone"
git init -q --bare "$ORIGIN"
git --git-dir="$ORIGIN" config core.hooksPath /dev/null
git init -q "$CLONE"
cd "$CLONE"
git config core.hooksPath /dev/null
git config user.email "test@example.com"
git config user.name "Test"
git remote add origin "$ORIGIN"
git push -q origin HEAD:refs/heads/main 2>/dev/null || true
git checkout -q -b main

commit() {
  # commit <name>: creates a commit on main and pushes it
  echo "$1" >> file.txt
  git add file.txt
  git commit -qm "$1"
  git push -q origin main
  git rev-parse HEAD
}

# Runs pick-release-candidate.sh; writes its stdout to $TEMP_DIR/pick.out and
# its exit status to $TEMP_DIR/pick.rc. (Function must not assign globals from
# a command substitution subshell — that loses them under set -u.)
run_pick() {
  local rc=0
  ( set +e; "$PICK" 2>"$TEMP_DIR/pick.err" ) >"$TEMP_DIR/pick.out" || rc=$?
  echo "$rc" > "$TEMP_DIR/pick.rc"
}

# --- certify.sh --------------------------------------------------------------

C1=$(commit c1)

CERTIFY_RC=0
CONTENT=$(git fetch origin refs/notes/certification:refs/notes/certification 2>/dev/null; \
  "$CERTIFY" "$C1" --run-url "https://example/run/1" --suite "suite-a" 2>"$TEMP_DIR/certify.err") || CERTIFY_RC=$?
assert_eq "$CERTIFY_RC" "0" "certify.sh succeeds on first run"
assert_contains "$CONTENT" "$C1" "certify.sh output names the commit"
assert_contains "$CONTENT" "https://example/run/1" "certify.sh output carries the run URL"
assert_contains "$CONTENT" "suite-a" "certify.sh output carries the suite"

# The note is on origin and on the commit
git fetch origin refs/notes/certification:refs/notes/certification 2>/dev/null || true
NOTED=$(git notes --ref=certification list | awk '{print $2}' | head -1)
assert_eq "$NOTED" "$C1" "certify.sh pushes a note on the commit"

# Idempotent re-run: exit 0, exactly one note
if "$CERTIFY" "$C1" --run-url "https://example/run/2" >/dev/null 2>>"$TEMP_DIR/certify.err"; then
  CERTIFY_RC2=0
else
  CERTIFY_RC2=$?
fi
assert_eq "$CERTIFY_RC2" "0" "certify.sh re-run is a no-op success"
N_NOTES=$(git notes --ref=certification list | wc -l | tr -d ' ')
assert_eq "$N_NOTES" "1" "certify.sh re-run does not duplicate the note"

# Invalid commit fails
if "$CERTIFY" deadbeefdeadbeefdeadbeefdeadbeefdeadbeef --run-url x >/dev/null 2>&1; then
  fail "certify.sh must reject an unknown commit"
fi
pass

# --- pick-release-candidate.sh -----------------------------------------------

# 1. Certified commit, no release tags yet -> candidate
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick returns the certified commit"
assert_eq "$OUT" "$C1" "pick candidate is the certified commit"

# 2. No certified commits at all -> skip
git update-ref -d refs/notes/certification
git push -q origin :refs/notes/certification 2>/dev/null || true
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "pick skips with no notes"
assert_contains "$OUT" "none:" "pick skip reason explains itself"

# 3. Newest certified commit released -> skip (never release twice from one
#    certified commit)
C2=$(commit c2)
"$CERTIFY" "$C2" --run-url "https://example/run/3" >/dev/null 2>&1
git tag -a v_1.53.0 -m "test" "$C2"
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "pick skips when the newest certified commit is released"
assert_contains "$OUT" "already released" "pick names the released state"

# 4. Certified commit newer than the last release tag -> candidate
C3=$(commit c3)
"$CERTIFY" "$C3" --run-url "https://example/run/4" >/dev/null 2>&1
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick returns a certified commit newer than the last tag"
assert_eq "$OUT" "$C3" "pick candidate is the newer certified commit"

# 5. Certified commit older than the last release tag (ancestor, unreleased)
#    -> skip: never release a commit older than the last release
git update-ref -d refs/notes/certification
git push -q origin :refs/notes/certification 2>/dev/null || true
"$CERTIFY" "$C1" --run-url "https://example/run/5" >/dev/null 2>&1
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "pick skips a certified commit older than the last tag"
assert_contains "$OUT" "predates the last release" "pick explains the ancestor rule"

# 6. No release tags, certified commit exists -> candidate (fresh install)
git tag -d v_1.53.0 >/dev/null
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick returns the certified commit when no tags exist"
assert_eq "$OUT" "$C1" "pick candidate without tags"

# 7. Several certified commits at once -> the tip-most one by history
#    position, not by committer date or SHA (guards the pipefail/SIGPIPE
#    failure mode of the rev-list|grep|head pipeline)
"$CERTIFY" "$C2" --run-url "https://example/run/6" >/dev/null 2>&1
"$CERTIFY" "$C3" --run-url "https://example/run/7" >/dev/null 2>&1
N_NOTES=$(git notes --ref=certification list | wc -l | tr -d ' ')
assert_eq "$N_NOTES" "3" "three certification notes accumulated"
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick survives multiple certified commits"
assert_eq "$OUT" "$C3" "pick candidate is the tip-most certified commit"

# 8. Maintenance-branch tag exclusion: a higher patch tag on a side branch
#    off C2 is not an ancestor of origin/main and must not stall C3 on main.
git tag -a v_1.53.0 -m "mainline 1.53.0" "$C2"
git checkout -q -b release/1.53._ "$C2"
echo "m1-patch" > maint.txt
git add maint.txt
git commit -qm "m1-patch"
M1=$(git rev-parse HEAD)
git tag -a v_1.53.1 -m "maintenance patch 1.53.1" "$M1"
git checkout -q main
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick ignores higher maintenance-branch tag"
assert_eq "$OUT" "$C3" "pick still selects mainline certified commit over maintenance tag"

# The maintenance tag must not hide the mainline tag when the newest certified
# commit already carries the mainline release tag.
git tag -f -a v_1.53.0 -m "mainline 1.53.0" "$C3" >/dev/null
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "pick skips released C3 with a higher maintenance tag"
assert_contains "$OUT" "already released (v_1.53.0)" "pick cites the mainline release tag"

# 9. Only a maintenance-branch tag exists (no mainline tag) -> still picks C3
git tag -d v_1.53.0 >/dev/null
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick succeeds when only a maintenance-branch tag exists"
assert_eq "$OUT" "$C3" "pick selects C3 when no mainline tag exists"

# 10. Numeric version sort: v_1.10.0 on C2 sorts newer than v_1.9.0 on C1.
#     Lexicographic sort would pick v_1.9.0 and falsely re-release C2.
git tag -d v_1.53.1 >/dev/null
git tag -a v_1.9.0 -m "1.9.0" "$C1"
git tag -a v_1.10.0 -m "1.10.0" "$C2"
git update-ref -d refs/notes/certification
git push -q origin :refs/notes/certification 2>/dev/null || true
"$CERTIFY" "$C2" --run-url "https://example/run/8" >/dev/null 2>&1
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "numeric sort recognizes v_1.10.0 as newer than v_1.9.0"
assert_contains "$OUT" "already released (v_1.10.0)" "numeric sort cites v_1.10.0"
git tag -d v_1.9.0 v_1.10.0 >/dev/null

# 11. Certified commit unreachable from origin/main (on maintenance branch only) -> skip
git update-ref -d refs/notes/certification
git push -q origin :refs/notes/certification 2>/dev/null || true
"$CERTIFY" "$M1" --run-url "https://example/run/9" >/dev/null 2>&1
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "pick skips certified commit unreachable from origin/main"
assert_contains "$OUT" "no certified commit is reachable from origin/main" "unreachable commit explains skip"

# 12. Merged side-branch commit is not on origin/main's --first-parent line:
#     never picked alone, and mainline C3 wins when both are certified.
git checkout -q -b feature-side "$C2"
echo "side" > side.txt
git add side.txt
git commit -qm "side-commit"
S1=$(git rev-parse HEAD)
git checkout -q main
git merge --no-ff --no-verify-signatures -qm "merge feature-side" feature-side
git push -q origin main
git update-ref -d refs/notes/certification
git push -q origin :refs/notes/certification 2>/dev/null || true
"$CERTIFY" "$S1" --run-url "https://example/run/10" >/dev/null 2>&1
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "10" "pick ignores certified commit on merged side branch"
assert_contains "$OUT" "no certified commit is reachable from origin/main" "side-branch skip reason"
"$CERTIFY" "$C3" --run-url "https://example/run/11" >/dev/null 2>&1
run_pick
OUT=$(cat "$TEMP_DIR/pick.out")
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "0" "pick selects mainline first-parent commit over merged side branch"
assert_eq "$OUT" "$C3" "pick returns C3 rather than S1"

# 13. Origin fetch transport failure (non-missing ref) fails loudly with exit 1
git remote set-url origin "$TEMP_DIR/nonexistent-origin.git"
run_pick
PICK_RC=$(cat "$TEMP_DIR/pick.rc")
assert_eq "$PICK_RC" "1" "origin transport failure exits 1"
assert_contains "$(cat "$TEMP_DIR/pick.err")" "failed to fetch refs/notes/certification" "origin transport failure reports fetch error"
git remote set-url origin "$ORIGIN"

# --- bump-ddtrace.sh ----------------------------------------------------------
# The script clones DataDog/dd-trace-java through gh; a stub gh serves a local
# bare remote clone and records the PR operations. Everything else runs for
# real: the TOML/LOCK edits, the commit, the push.

BUMP="$ROOT/.github/scripts/bump-ddtrace.sh"
DDORIGIN="$TEMP_DIR/dd-origin"
GH_STUB_BIN="$TEMP_DIR/gh-stub-bin"
mkdir "$GH_STUB_BIN"
# The stub clone checks out the remote's default HEAD; both repos must be on
# main or the clone's working tree is empty (unborn HEAD) and the script's
# TOML read fails.
git init -q --bare -b main "$DDORIGIN"
git -C "$DDORIGIN" config core.hooksPath /dev/null
git init -q -b main "$TEMP_DIR/ddrepo"
cd "$TEMP_DIR/ddrepo"
git config core.hooksPath /dev/null
git config user.email "test@example.com"
git config user.name "Test"
git remote add origin "$DDORIGIN"
mkdir -p gradle dd-java-agent/ddprof-lib
printf 'ddprof = "1.49.0"\n' > gradle/libs.versions.toml
printf 'com.datadoghq:ddprof:1.49.0=runtimeClasspath\n' > dd-java-agent/ddprof-lib/gradle.lockfile
git add -A
git commit -qm "dd-trace-java baseline"
git push -q origin main

# gh stub: `gh repo clone` copies the local bare repo; `gh pr list` honors
# GH_PR_LIST_FAIL / GH_EXISTING_PR; `gh pr create` prints a URL; `gh auth` succeeds.
cat > "$GH_STUB_BIN/gh" <<EOF
#!/usr/bin/env bash
echo "gh stub: \$*" >> "$TEMP_DIR/gh.log"
case "\$1" in
  auth) exit 0 ;;
  repo) shift; [ "\$1" == clone ] && git clone -q "$DDORIGIN" "\$3" --depth 1 --no-tags && exit 0 ;;
  pr)
    case "\$2" in
      list)
        [ "\${GH_PR_LIST_FAIL:-0}" = 1 ] && { echo "simulated gh pr list failure" >&2; exit 1; }
        [ -n "\${GH_EXISTING_PR:-}" ] && echo "\$GH_EXISTING_PR"
        exit 0 ;;
      create) echo "https://example/dd-trace-java/pull/1" ; exit 0 ;;
    esac ;;
esac
echo "unexpected gh invocation: \$*" >&2
exit 90
EOF
chmod +x "$GH_STUB_BIN/gh"

run_bump() {
  # run_bump <version> <rc-file> [out-file]; the script clones through the gh
  # stub and pushes to the local bare origin; the rc is captured inside the
  # subshell so the parent's set -e never sees the script's exit status.
  local version="$1"
  (
    set +e
    cd "$TEMP_DIR/ddrepo"
    PATH="$GH_STUB_BIN:$PATH" DDTRACE_GH_TOKEN=stub-token \
      "$BUMP" "$version" "https://example/notes" 2>"$TEMP_DIR/bump.err"
    echo $? > "$2"
  ) > "${3:-$TEMP_DIR/bump.out}"
}

# 1. Forward bump: updates both files, commits, pushes, opens a PR.
: > "$TEMP_DIR/gh.log"
run_bump "1.50.0" "$TEMP_DIR/bump.rc" "$TEMP_DIR/bump.out"
assert_eq "$(cat "$TEMP_DIR/bump.rc")" "0" "bump succeeds on a forward version"
assert_contains "$(cat "$TEMP_DIR/bump.out")" "https://example/dd-trace-java/pull/1" "bump opens the PR"
assert_contains "$(git -C "$DDORIGIN" show ddprof/bump-1.50.0:gradle/libs.versions.toml)" 'ddprof = "1.50.0"' "bump updates the TOML"
assert_contains "$(git -C "$DDORIGIN" show ddprof/bump-1.50.0:dd-java-agent/ddprof-lib/gradle.lockfile)" 'com.datadoghq:ddprof:1.50.0=' "bump updates the lockfile"

# 2. Downgrade against a newer pin: skip with exit 0, no PR.
git -C "$TEMP_DIR/ddrepo" checkout -q main
printf 'ddprof = "1.51.0"\n' > gradle/libs.versions.toml
git -C "$TEMP_DIR/ddrepo" add -A && git -C "$TEMP_DIR/ddrepo" commit -qm "pin 1.51.0"
git -C "$TEMP_DIR/ddrepo" push -q origin HEAD:refs/heads/main
run_bump "1.50.0" "$TEMP_DIR/bump2.rc" "$TEMP_DIR/bump2.out"
assert_eq "$(cat "$TEMP_DIR/bump2.rc")" "0" "downgrade against a newer pin skips with exit 0"
assert_contains "$(cat "$TEMP_DIR/bump2.out")" "skipping 1.50.0" "downgrade skip names the versions"
assert_contains "$(git -C "$DDORIGIN" show main:gradle/libs.versions.toml)" 'ddprof = "1.51.0"' "downgrade skip leaves the pin untouched"

# 3. Missing lockfile: the TOML still updates and the PR still opens.
git -C "$TEMP_DIR/ddrepo" checkout -q main
git rm -q dd-java-agent/ddprof-lib/gradle.lockfile
printf 'ddprof = "1.49.0"\n' > gradle/libs.versions.toml
git -C "$TEMP_DIR/ddrepo" add -A && git -C "$TEMP_DIR/ddrepo" commit -qm "drop lockfile"
git -C "$TEMP_DIR/ddrepo" push -q origin HEAD:refs/heads/main
# A version unique to this case: the assertion must only pass if THIS run
# pushed, not on the branch test 1 created.
run_bump "1.50.1" "$TEMP_DIR/bump3.rc"
assert_eq "$(cat "$TEMP_DIR/bump3.rc")" "0" "missing lockfile does not fail the bump"
assert_contains "$(git -C "$DDORIGIN" show ddprof/bump-1.50.1:gradle/libs.versions.toml)" 'ddprof = "1.50.1"' "missing-lockfile bump still updates the TOML"

# 4. No token: documented skip exit 3.
( set +e
  cd "$TEMP_DIR/ddrepo"
  env -u DDTRACE_GH_TOKEN PATH="$GH_STUB_BIN:$PATH" "$BUMP" 1.52.0 \
    >"$TEMP_DIR/bump4.out" 2>"$TEMP_DIR/bump4.err"
  echo $? > "$TEMP_DIR/bump4.rc"
)
assert_eq "$(cat "$TEMP_DIR/bump4.rc")" "3" "missing token skips with exit 3"

# Restore ddrepo to a standard baseline with both TOML and lockfile at 1.49.0.
git -C "$TEMP_DIR/ddrepo" checkout -q main
mkdir -p "$TEMP_DIR/ddrepo/dd-java-agent/ddprof-lib"
printf 'ddprof = "1.49.0"\n' > "$TEMP_DIR/ddrepo/gradle/libs.versions.toml"
printf 'com.datadoghq:ddprof:1.49.0=runtimeClasspath\n' > "$TEMP_DIR/ddrepo/dd-java-agent/ddprof-lib/gradle.lockfile"
git -C "$TEMP_DIR/ddrepo" add -A
git -C "$TEMP_DIR/ddrepo" commit -qm "restore 1.49.0 baseline"
git -C "$TEMP_DIR/ddrepo" push -q origin HEAD:refs/heads/main

# 5. Existing open PR skip path: exits 0 without pushing branch or creating PR.
: > "$TEMP_DIR/gh.log"
GH_EXISTING_PR=42 run_bump "1.53.0" "$TEMP_DIR/bump5.rc" "$TEMP_DIR/bump5.out"
assert_eq "$(cat "$TEMP_DIR/bump5.rc")" "0" "existing open PR skips with exit 0"
assert_contains "$(cat "$TEMP_DIR/bump5.out")" "Open bump PR already exists: #42" "existing open PR reports PR number"
if git -C "$DDORIGIN" show-ref --verify --quiet refs/heads/ddprof/bump-1.53.0; then
  fail "existing open PR skip must not push bump branch"
fi
pass
assert_contains "$(cat "$TEMP_DIR/gh.log")" "pr list --head ddprof/bump-1.53.0 --state open" "checks open PR for exact bump branch"
assert_not_contains "$(cat "$TEMP_DIR/gh.log")" "pr create" "existing open PR skip does not create a PR"

# 6. Already pinned to the exact same version -> skip exit 0, no push, no PR.
: > "$TEMP_DIR/gh.log"
run_bump "1.49.0" "$TEMP_DIR/bump6.rc" "$TEMP_DIR/bump6.out"
assert_eq "$(cat "$TEMP_DIR/bump6.rc")" "0" "same-version pin skips with exit 0"
assert_contains "$(cat "$TEMP_DIR/bump6.out")" "already pins ddprof 1.49.0; nothing to do" "same-version skip explains itself"
if git -C "$DDORIGIN" show-ref --verify --quiet refs/heads/ddprof/bump-1.49.0; then
  fail "same-version skip must not push a branch"
fi
pass
assert_not_contains "$(cat "$TEMP_DIR/gh.log")" "pr create" "same-version skip does not create a PR"

# 7. Stale remote branch from a closed PR: non-fast-forward reject triggers
#    delete-and-recreate, then opens a fresh PR.
git -C "$TEMP_DIR/ddrepo" checkout -q -b stale-1.54 main
echo "stale" > "$TEMP_DIR/ddrepo/stale.txt"
git -C "$TEMP_DIR/ddrepo" add stale.txt
git -C "$TEMP_DIR/ddrepo" commit -qm "stale previous attempt"
STALE_SHA=$(git -C "$TEMP_DIR/ddrepo" rev-parse HEAD)
git -C "$TEMP_DIR/ddrepo" push -q origin HEAD:refs/heads/ddprof/bump-1.54.0
git -C "$TEMP_DIR/ddrepo" checkout -q main
: > "$TEMP_DIR/gh.log"
run_bump "1.54.0" "$TEMP_DIR/bump7.rc" "$TEMP_DIR/bump7.out"
assert_eq "$(cat "$TEMP_DIR/bump7.rc")" "0" "stale remote branch is recreated on non-fast-forward"
NEW_SHA=$(git -C "$DDORIGIN" rev-parse refs/heads/ddprof/bump-1.54.0)
assert_ne "$STALE_SHA" "$NEW_SHA" "recreated branch replaces stale commit"
assert_contains "$(git -C "$DDORIGIN" show ddprof/bump-1.54.0:gradle/libs.versions.toml)" 'ddprof = "1.54.0"' "recreated branch updates TOML"
assert_contains "$(git -C "$DDORIGIN" show ddprof/bump-1.54.0:dd-java-agent/ddprof-lib/gradle.lockfile)" 'com.datadoghq:ddprof:1.54.0=' "recreated branch updates lockfile"
assert_contains "$(cat "$TEMP_DIR/gh.log")" "pr create" "recreated branch opens a PR"

# 8. gh pr list lookup failure aborts without touching an existing remote branch.
git -C "$TEMP_DIR/ddrepo" checkout -q -b existing-1.55 main
echo "keep" > "$TEMP_DIR/ddrepo/keep.txt"
git -C "$TEMP_DIR/ddrepo" add keep.txt
git -C "$TEMP_DIR/ddrepo" commit -qm "open PR branch"
KEEP_SHA=$(git -C "$TEMP_DIR/ddrepo" rev-parse HEAD)
git -C "$TEMP_DIR/ddrepo" push -q origin HEAD:refs/heads/ddprof/bump-1.55.0
git -C "$TEMP_DIR/ddrepo" checkout -q main
: > "$TEMP_DIR/gh.log"
GH_PR_LIST_FAIL=1 run_bump "1.55.0" "$TEMP_DIR/bump8.rc" "$TEMP_DIR/bump8.out"
assert_ne "0" "$(cat "$TEMP_DIR/bump8.rc")" "gh pr list failure aborts non-zero"
assert_eq "$KEEP_SHA" "$(git -C "$DDORIGIN" rev-parse refs/heads/ddprof/bump-1.55.0)" "gh pr list failure leaves remote branch untouched"
assert_not_contains "$(cat "$TEMP_DIR/gh.log")" "pr create" "gh pr list failure does not open a PR"

# 9. Push failure other than non-fast-forward fails loudly without deleting branch.
PROTECTED_SHA=$(git -C "$DDORIGIN" rev-parse refs/heads/main)
git -C "$TEMP_DIR/ddrepo" push -q origin main:refs/heads/ddprof/bump-1.56.0
PRERECEIVE_LOG="$TEMP_DIR/prereceive.log"
: > "$PRERECEIVE_LOG"
mkdir -p "$DDORIGIN/hooks"
git -C "$DDORIGIN" config core.hooksPath "$DDORIGIN/hooks"
cat > "$DDORIGIN/hooks/pre-receive" <<EOF
#!/usr/bin/env bash
cat >> "$PRERECEIVE_LOG"
echo "remote rejected: permission denied" >&2
exit 1
EOF
chmod +x "$DDORIGIN/hooks/pre-receive"
: > "$TEMP_DIR/gh.log"
run_bump "1.56.0" "$TEMP_DIR/bump9.rc" "$TEMP_DIR/bump9.out"
rm -f "$DDORIGIN/hooks/pre-receive"
git -C "$DDORIGIN" config core.hooksPath /dev/null
assert_ne "0" "$(cat "$TEMP_DIR/bump9.rc")" "non-FF-unrelated push failure aborts non-zero"
assert_contains "$(cat "$TEMP_DIR/bump.err")" "permission denied" "push error is surfaced on stderr"
assert_eq "$PROTECTED_SHA" "$(git -C "$DDORIGIN" rev-parse refs/heads/ddprof/bump-1.56.0)" "non-FF-unrelated push failure keeps remote branch"
assert_eq "1" "$(wc -l < "$PRERECEIVE_LOG" | tr -d ' ')" "non-FF-unrelated push failure attempts one ref change"
read -r _ PUSH_NEW_OID PUSH_REF < "$PRERECEIVE_LOG"
assert_eq "refs/heads/ddprof/bump-1.56.0" "$PUSH_REF" "rejected push targets the bump branch"
# A rejected deletion logs all-zero new OID; the update must not.
assert_ne "" "${PUSH_NEW_OID//0/}" "rejected push attempts to update the bump branch"
assert_not_contains "$(cat "$TEMP_DIR/gh.log")" "pr create" "push failure does not open a PR"

# 10. Usage error (missing version arg) -> exit 2; missing TOML entry -> exit 1.
( set +e
  cd "$TEMP_DIR/ddrepo"
  PATH="$GH_STUB_BIN:$PATH" DDTRACE_GH_TOKEN=stub-token "$BUMP" \
    >"$TEMP_DIR/bump10a.out" 2>"$TEMP_DIR/bump10a.err"
  echo $? > "$TEMP_DIR/bump10a.rc"
)
assert_eq "2" "$(cat "$TEMP_DIR/bump10a.rc")" "missing version argument exits 2"

printf 'other = "1.0.0"\n' > "$TEMP_DIR/ddrepo/gradle/libs.versions.toml"
git -C "$TEMP_DIR/ddrepo" add gradle/libs.versions.toml
git -C "$TEMP_DIR/ddrepo" commit -qm "drop ddprof entry"
git -C "$TEMP_DIR/ddrepo" push -q origin HEAD:refs/heads/main
run_bump "1.57.0" "$TEMP_DIR/bump10b.rc" "$TEMP_DIR/bump10b.out"
assert_eq "1" "$(cat "$TEMP_DIR/bump10b.rc")" "missing ddprof TOML entry exits 1"
assert_contains "$(cat "$TEMP_DIR/bump.err")" "no ddprof version entry found" "missing ddprof TOML entry explains failure"

echo "PASS: $TESTS assertions"
