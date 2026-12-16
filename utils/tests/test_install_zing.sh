#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
# Hermetic tests for utils/install-zing.sh.
# Run with: bash utils/tests/test_install_zing.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
INSTALLER="$SCRIPT_DIR/../install-zing.sh"
TESTS=0
FAILED=0

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() {
  TESTS=$((TESTS + 1))
  FAILED=$((FAILED + 1))
  echo "FAIL: $*" >&2
}

assert_eq() {
  local want=$1 got=$2 label=$3
  if [[ "$want" == "$got" ]]; then
    pass
  else
    fail "$label: expected '$want', got '$got'"
  fi
}

assert_contains() {
  local haystack=$1 needle=$2 label=$3
  if [[ "$haystack" == *"$needle"* ]]; then
    pass
  else
    fail "$label: expected output to contain '$needle', got: $haystack"
  fi
}

# Build valid and invalid fixture tarballs once.
GOOD_TREE="$TEMP_DIR/good-tree/zing-root"
mkdir -p "$GOOD_TREE/bin"
printf '#!/bin/sh\necho Zing\n' > "$GOOD_TREE/bin/java"
chmod +x "$GOOD_TREE/bin/java"
GOOD_TAR="$TEMP_DIR/good.tar.gz"
tar -czf "$GOOD_TAR" -C "$TEMP_DIR/good-tree" zing-root
if command -v sha256sum >/dev/null 2>&1; then
  GOOD_SHA=$(sha256sum "$GOOD_TAR" | awk '{print $1}')
else
  GOOD_SHA=$(shasum -a 256 "$GOOD_TAR" | awk '{print $1}')
fi

NOJAVA_TREE="$TEMP_DIR/nojava-tree/zing-root"
mkdir -p "$NOJAVA_TREE/bin"
touch "$NOJAVA_TREE/bin/README"
NOJAVA_TAR="$TEMP_DIR/nojava.tar.gz"
tar -czf "$NOJAVA_TAR" -C "$TEMP_DIR/nojava-tree" zing-root

# Fake bin directory with curl, sha256sum, sleep, and ldd shims.
FAKE_BIN="$TEMP_DIR/bin"
mkdir -p "$FAKE_BIN"

cat > "$FAKE_BIN/sleep" <<'EOF'
#!/usr/bin/env bash
exit 0
EOF
chmod +x "$FAKE_BIN/sleep"

cat > "$FAKE_BIN/ldd" <<'EOF'
#!/usr/bin/env bash
if [[ "${FAKE_LDD_MUSL:-0}" == "1" ]]; then
  echo "musl libc (x86_64)"
else
  echo "ldd (GNU libc) 2.39"
fi
EOF
chmod +x "$FAKE_BIN/ldd"

# Fake curl controlled by FAKE_CURL_SCRIPT (file with one "<exit> <code> <src>" per line).
cat > "$FAKE_BIN/curl" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
out=""
url=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --output|-o) out="$2"; shift 2 ;;
    --write-out|-w|--connect-timeout|--speed-limit|--speed-time|--max-time) shift 2 ;;
    --location|--silent|--show-error|-L|-s|-S) shift ;;
    *) url="$1"; shift ;;
  esac
done
count=0
if [[ -f "${FAKE_CURL_CALLS}" ]]; then
  count=$(wc -l < "${FAKE_CURL_CALLS}" | tr -d ' ')
fi
echo "${url}" >> "${FAKE_CURL_CALLS}"
idx=$((count + 1))
line=$(sed -n "${idx}p" "${FAKE_CURL_SCRIPT}")
if [[ -z "${line}" ]]; then
  line=$(tail -n 1 "${FAKE_CURL_SCRIPT}")
fi
read -r rc code src <<< "${line}"
if [[ "${src}" != "-" && -n "${out}" ]]; then
  cp "${src}" "${out}"
elif [[ -n "${out}" ]]; then
  printf 'not-a-tarball' > "${out}"
fi
printf '%s' "${code}"
exit "${rc}"
EOF
chmod +x "$FAKE_BIN/curl"

# Fake sha256sum that accepts GOOD_SHA whenever FAKE_ACCEPT_GOOD_SHA=1,
# so we can test both the match and mismatch branches without forging a real 330MB archive.
cat > "$FAKE_BIN/sha256sum" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
if [[ "${FAKE_SHA_MODE:-match_good}" == "mismatch" ]]; then
  exit 1
fi
read -r _expected file
if command -v shasum >/dev/null 2>&1; then
  actual=$(shasum -a 256 "$file" | awk '{print $1}')
else
  actual=$(/usr/bin/sha256sum "$file" | awk '{print $1}')
fi
if [[ "$actual" == "$FAKE_GOOD_SHA" || "$actual" == "$FAKE_NOJAVA_SHA" ]]; then
  exit 0
fi
exit 1
EOF
chmod +x "$FAKE_BIN/sha256sum"

if command -v shasum >/dev/null 2>&1; then
  NOJAVA_SHA=$(shasum -a 256 "$NOJAVA_TAR" | awk '{print $1}')
else
  NOJAVA_SHA=$(/usr/bin/sha256sum "$NOJAVA_TAR" | awk '{print $1}')
fi

run_installer() {
  local calls="$TEMP_DIR/calls-$TESTS"
  : > "$calls"
  PATH="$FAKE_BIN:/usr/bin:/bin" \
    ZING_HOST_OS="${ZING_HOST_OS:-Linux}" \
    FAKE_CURL_CALLS="$calls" \
    FAKE_CURL_SCRIPT="${FAKE_CURL_SCRIPT:-$TEMP_DIR/default-curl}" \
    FAKE_GOOD_SHA="$GOOD_SHA" \
    FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
    FAKE_SHA_MODE="${FAKE_SHA_MODE:-match_good}" \
    FAKE_LDD_MUSL="${FAKE_LDD_MUSL:-0}" \
    bash "$INSTALLER" "$@"
}

echo "0 200 $GOOD_TAR" > "$TEMP_DIR/default-curl"

# 1. --print-url and --print-sha256 across arch aliases and versions
for spec in \
  "17 x64 zing26.01.0.0-11-jdk17.0.17.0.101-linux_x64.tar.gz e34d1949c1d2144152b2f4cd3c47ee63de2f0c4a050d12ac2ee6083d4ccaf018" \
  "17 amd64 zing26.01.0.0-11-jdk17.0.17.0.101-linux_x64.tar.gz e34d1949c1d2144152b2f4cd3c47ee63de2f0c4a050d12ac2ee6083d4ccaf018" \
  "17 aarch64 zing26.01.0.0-11-jdk17.0.17.0.101-linux_aarch64.tar.gz fa030a57d535342817965cead8ba2d117770c1c817823fb49c351a6eaee00fbf" \
  "21 x86_64 zing26.01.0.0-11-jdk21.0.9.0.101-linux_x64.tar.gz b0d835077d4b5cf2c3951280cb68e2d7bff1de7ddf637d7f6ff57a277b1d2bf7" \
  "21 arm64 zing26.01.0.0-11-jdk21.0.9.0.101-linux_aarch64.tar.gz 0fc556dce8449e350173376e8151c48d46c717e7e31328ddfbea6df812c97867"; do
  read -r ver arch fname sha <<< "$spec"
  got_url=$(bash "$INSTALLER" --print-url --version="$ver" --arch="$arch")
  assert_eq "https://cdn.azul.com/zing/releases/tgz/$fname" "$got_url" "print-url $ver/$arch"
  got_sha=$(bash "$INSTALLER" --print-sha256 --version="$ver" --arch="$arch")
  assert_eq "$sha" "$got_sha" "print-sha256 $ver/$arch"
done

# 2. Invalid version / arch / option / OS / musl fail closed before curl
rc=0; out=$(run_installer --version=25 --arch=x64 2>&1) || rc=$?
assert_eq 1 "$rc" "unsupported version 25 fails"
assert_contains "$out" "Unsupported Zing JDK version: 25" "unsupported version message"

rc=0; out=$(run_installer --version=21 --arch=ppc64 2>&1) || rc=$?
assert_eq 1 "$rc" "unsupported arch fails"
assert_contains "$out" "Unsupported Zing architecture: ppc64" "unsupported arch message"

rc=0; out=$(ZING_HOST_OS=Darwin run_installer --version=21 --arch=x64 2>&1) || rc=$?
assert_eq 1 "$rc" "non-Linux OS fails"
assert_contains "$out" "run-containers-tests.sh --jdk=21-zing" "macOS hint"

rc=0; out=$(LIBC_VARIANT=musl run_installer --version=21 --arch=x64 2>&1) || rc=$?
assert_eq 1 "$rc" "LIBC_VARIANT=musl fails"
assert_contains "$out" "Zing requires glibc" "musl LIBC_VARIANT message"

rc=0; out=$(FAKE_LDD_MUSL=1 run_installer --version=21 --arch=x64 2>&1) || rc=$?
assert_eq 1 "$rc" "detected musl fails"
assert_contains "$out" "detected musl libc" "musl detection message"

# 3. Successful install + trailing slash normalization + cache hit + --env
DEST1="$TEMP_DIR/install 1"
CALLS="$TEMP_DIR/calls-install1"
: > "$CALLS"
stdout=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="${DEST1}/" 2>"$TEMP_DIR/err1")
assert_eq "$DEST1" "$stdout" "install prints normalized dest path"
assert_eq 1 "$(wc -l < "$CALLS" | tr -d ' ')" "downloaded once"
test -x "$DEST1/bin/java" && pass || fail "bin/java executable"

# Second call with --env reuses cache without calling curl
env_out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$DEST1" --env 2>"$TEMP_DIR/err2")
assert_eq 1 "$(wc -l < "$CALLS" | tr -d ' ')" "cache hit does not call curl"
assert_contains "$env_out" "export JAVA_TEST_HOME=" "--env prints export"
(eval "$env_out" && [[ "$JAVA_TEST_HOME" == "$DEST1" ]]) && pass || fail "--env eval sets JAVA_TEST_HOME with space"

# Stale marker refreshes cache. Replacing a marker-managed destination
# requires flock (the no-flock path cannot carry exclusive ownership through
# the destructive phase and refuses); skip on hosts without flock.
if command -v flock >/dev/null 2>&1; then
  echo "stale-sha" > "$DEST1/.zing-sha256"
  PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS" \
    FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
    bash "$INSTALLER" --version=21 --arch=x64 --dest="$DEST1" >/dev/null 2>&1
  assert_eq 2 "$(wc -l < "$CALLS" | tr -d ' ')" "stale marker triggers re-download"
else
  pass "stale marker refresh requires flock (unavailable here; covered on CI)"
fi

# 4. SHA-256 mismatch: every attempt is rejected before the archive is
# parsed, then the run fails without touching the destination.
DEST_BADSHA="$TEMP_DIR/badsha"
CALLS_BADSHA="$TEMP_DIR/calls-badsha"
: > "$CALLS_BADSHA"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS_BADSHA" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  FAKE_SHA_MODE=mismatch \
  bash "$INSTALLER" --version=17 --arch=aarch64 --dest="$DEST_BADSHA" 2>&1) || rc=$?
assert_eq 1 "$rc" "sha mismatch exits 1"
assert_eq 5 "$(wc -l < "$CALLS_BADSHA" | tr -d ' ')" "sha mismatch retries every attempt"
assert_contains "$out" "does not match the pinned SHA-256" "sha mismatch message"
assert_contains "$out" "Could not download a valid Zing archive" "sha mismatch exhausts attempts"
[[ ! -e "$DEST_BADSHA" ]] && pass || fail "sha mismatch leaves dest absent"

# 5. HTTP 404 fails without retrying
echo "0 404 -" > "$TEMP_DIR/curl-404"
CALLS_404="$TEMP_DIR/calls-404"
: > "$CALLS_404"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS_404" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/curl-404" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=17 --arch=x64 --dest="$TEMP_DIR/d404" 2>&1) || rc=$?
assert_eq 1 "$rc" "HTTP 404 exits 1"
assert_eq 1 "$(wc -l < "$CALLS_404" | tr -d ' ')" "HTTP 404 does not retry"
assert_contains "$out" "HTTP 404" "HTTP 404 message"

# 6. Transient 503 + corrupt body then 200 succeeds on attempt 3
cat > "$TEMP_DIR/curl-retry" <<EOF
0 503 -
0 200 -
0 200 $GOOD_TAR
EOF
CALLS_RETRY="$TEMP_DIR/calls-retry"
: > "$CALLS_RETRY"
DEST_RETRY="$TEMP_DIR/retry-ok"
PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS_RETRY" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/curl-retry" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=aarch64 --dest="$DEST_RETRY" >/dev/null 2>&1
assert_eq 3 "$(wc -l < "$CALLS_RETRY" | tr -d ' ')" "retried transient 503 and corrupt tarball"
test -x "$DEST_RETRY/bin/java" && pass || fail "retry install succeeded"

# 7. Archive missing bin/java fails closed
echo "0 200 $NOJAVA_TAR" > "$TEMP_DIR/curl-nojava"
DEST_NOJAVA="$TEMP_DIR/nojava"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$TEMP_DIR/calls-nojava" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/curl-nojava" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$DEST_NOJAVA" 2>&1) || rc=$?
assert_eq 1 "$rc" "missing bin/java exits 1"
assert_contains "$out" "does not contain an executable JDK" "missing bin/java message"
[[ ! -e "$DEST_NOJAVA" ]] && pass || fail "missing bin/java leaves dest absent"

# 8. Exhausted budget fails without calling curl
CALLS_BUDGET="$TEMP_DIR/calls-budget"
: > "$CALLS_BUDGET"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=0 \
  FAKE_CURL_CALLS="$CALLS_BUDGET" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$TEMP_DIR/dbudget" 2>&1) || rc=$?
assert_eq 1 "$rc" "exhausted budget exits 1"
assert_eq 0 "$(wc -l < "$CALLS_BUDGET" | tr -d ' ')" "exhausted budget skips curl"
# With flock the budget is consumed by lock acquisition; without it the
# download stage reports the spent budget.
if PATH="$FAKE_BIN:/usr/bin:/bin" command -v flock >/dev/null 2>&1; then
  assert_contains "$out" "Timed out waiting for Zing install lock" "budget message (flock)"
else
  assert_contains "$out" "did not finish within 0 s" "budget message (no flock)"
fi

# 9. Destination safety and incomplete-cache guards
rc=0
out=$(ZING_HOST_OS=Linux bash "$INSTALLER" --version=21 --arch=x64 --dest="" 2>&1) || rc=$?
assert_eq 1 "$rc" "empty --dest= exits 1"
assert_contains "$out" "Invalid destination directory" "empty --dest= message"

UNMANAGED_DIR="$TEMP_DIR/unmanaged-dir"
mkdir -p "$UNMANAGED_DIR"
echo "keep-me" > "$UNMANAGED_DIR/precious.txt"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$TEMP_DIR/calls-unmanaged" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$UNMANAGED_DIR" 2>&1) || rc=$?
assert_eq 1 "$rc" "non-empty non-Zing dest exits 1"
assert_contains "$out" "Refusing to overwrite non-empty directory" "unmanaged dest message"
assert_eq "keep-me" "$(cat "$UNMANAGED_DIR/precious.txt")" "unmanaged dest files preserved"

MARKER_ONLY="$TEMP_DIR/marker-only"
mkdir -p "$MARKER_ONLY"
bash "$INSTALLER" --print-sha256 --version=21 --arch=x64 > "$MARKER_ONLY/.zing-sha256"
CALLS_MO="$TEMP_DIR/calls-marker-only"
: > "$CALLS_MO"
if command -v flock >/dev/null 2>&1; then
  PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS_MO" \
    FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
    bash "$INSTALLER" --version=21 --arch=x64 --dest="$MARKER_ONLY" >/dev/null 2>&1
  assert_eq 1 "$(wc -l < "$CALLS_MO" | tr -d ' ')" "marker without bin/java triggers reinstall"
  test -x "$MARKER_ONLY/bin/java" && pass || fail "marker-only dest reinstalled bin/java"
else
  # Replacing a marker-managed destination requires flock; the repair path
  # is exercised on CI hosts where flock is present.
  pass "marker-only dest repair requires flock (unavailable here; covered on CI)"
fi

# Symlink destination is refused before touching the target
LINK_TARGET="$TEMP_DIR/link-target"
mkdir -p "$LINK_TARGET"
LINK_DEST="$TEMP_DIR/link-dest"
ln -s "$LINK_TARGET" "$LINK_DEST"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$TEMP_DIR/calls-link" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$LINK_DEST" 2>&1) || rc=$?
assert_eq 1 "$rc" "symlink dest exits 1"
assert_contains "$out" "is not a directory" "symlink dest message"

# 9b. Musl detection when ldd --version prints musl banner and exits 1
MUSL_BIN="$TEMP_DIR/musl-bin"
mkdir -p "$MUSL_BIN"
cat > "$MUSL_BIN/ldd" <<'EOF'
#!/usr/bin/env bash
echo "musl libc (x86_64)" >&2
exit 1
EOF
chmod +x "$MUSL_BIN/ldd"
CALLS_MUSL="$TEMP_DIR/calls-musl-ldd"
: > "$CALLS_MUSL"
rc=0
out=$(PATH="$MUSL_BIN:$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux LIBC_VARIANT="" \
  FAKE_CURL_CALLS="$CALLS_MUSL" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$TEMP_DIR/dmusl" 2>&1) || rc=$?
assert_eq 1 "$rc" "musl ldd exit 1 rejected"
assert_contains "$out" "detected musl libc" "musl ldd rejection message"
assert_eq 0 "$(wc -l < "$CALLS_MUSL" | tr -d ' ')" "musl ldd rejects before curl"

# 9c. Concurrent installs sharing --dest serialize under lock and download once
CONC_DEST="$TEMP_DIR/dconc"
CALLS_CONC="$TEMP_DIR/calls-conc"
: > "$CALLS_CONC"
CONC_BIN="$TEMP_DIR/conc-bin"
mkdir -p "$CONC_BIN"
cat > "$CONC_BIN/curl" <<EOF
#!/usr/bin/env bash
sleep 0.4
exec "$FAKE_BIN/curl" "\$@"
EOF
chmod +x "$CONC_BIN/curl"
PATH="$CONC_BIN:$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS_CONC" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$CONC_DEST" >"$TEMP_DIR/conc1.out" 2>"$TEMP_DIR/conc1.err" &
pid1=$!
PATH="$CONC_BIN:$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$CALLS_CONC" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$CONC_DEST" >"$TEMP_DIR/conc2.out" 2>"$TEMP_DIR/conc2.err" &
pid2=$!
rc1=0; rc2=0
wait "$pid1" || rc1=$?
wait "$pid2" || rc2=$?
assert_eq 0 "$rc1" "concurrent install #1 exits 0"
assert_eq 0 "$rc2" "concurrent install #2 exits 0"
assert_eq "$CONC_DEST" "$(cat "$TEMP_DIR/conc1.out")" "concurrent install #1 returns dest"
assert_eq "$CONC_DEST" "$(cat "$TEMP_DIR/conc2.out")" "concurrent install #2 returns dest"
assert_eq 1 "$(wc -l < "$CALLS_CONC" | tr -d ' ')" "concurrent installs invoke curl only once"
test -x "$CONC_DEST/bin/java" && pass || fail "concurrent install produced executable bin/java"
nested_stage=$(find "$CONC_DEST" -maxdepth 1 -name '.zing-stage.*' | wc -l | tr -d ' ')
assert_eq 0 "$nested_stage" "concurrent install leaves no nested stage dir"

# 9d. Unmanaged files created in DEST mid-download are preserved
MID_DEST="$TEMP_DIR/dmid"
MID_BIN="$TEMP_DIR/mid-bin"
mkdir -p "$MID_BIN"
cat > "$MID_BIN/curl" <<EOF
#!/usr/bin/env bash
mkdir -p "$MID_DEST"
echo "mid-download" > "$MID_DEST/external.txt"
exec "$FAKE_BIN/curl" "\$@"
EOF
chmod +x "$MID_BIN/curl"
rc=0
out=$(PATH="$MID_BIN:$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux FAKE_CURL_CALLS="$TEMP_DIR/calls-mid" \
  FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$MID_DEST" 2>&1) || rc=$?
assert_eq 1 "$rc" "mid-download unmanaged file aborts replacement"
assert_contains "$out" "Refusing to overwrite non-empty directory" "mid-download unmanaged dest message"
assert_eq "mid-download" "$(cat "$MID_DEST/external.txt")" "mid-download unmanaged file preserved"

# 9e. A lock file owned by a dead PID is recovered automatically
# Force cache hit on CONC_DEST after planting a stale lock owned by a dead PID.
(exit 0) &
dead_pid=$!
wait "$dead_pid"
STALE_LOCK="$TEMP_DIR/.dconc.zing.lock"
printf '%s\n' "$dead_pid" > "$STALE_LOCK"
# An abandoned lock is old: backdate it so the owner-heartbeat heuristic
# (mtime freshness) does not read the planted record as a live install.
touch -t "$(date -v-5M +%Y%m%d%H%M 2>/dev/null || date -d '5 minutes ago' +%Y%m%d%H%M)" "$STALE_LOCK"
CALLS_STALE="$TEMP_DIR/calls-stale-lock"
: > "$CALLS_STALE"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=5 \
  FAKE_CURL_CALLS="$CALLS_STALE" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$CONC_DEST" 2>"$TEMP_DIR/stale.err") || rc=$?
assert_eq 0 "$rc" "abandoned lock recovered and reused cache"
assert_eq "$CONC_DEST" "$out" "abandoned lock returns dest"
assert_eq 0 "$(wc -l < "$CALLS_STALE" | tr -d ' ')" "abandoned lock reused cache without curl"
# The installing installer released the record on exit: the dead pid is
# gone and the lock file (and its inode) remains for flock holders.
owner_pid=$(tail -n 1 "$STALE_LOCK" 2>/dev/null || true)
if [[ "$owner_pid" != "$dead_pid" ]]; then
  pass "dead owner pid released from the lock record"
else
  fail "dead owner pid still recorded in the lock file"
fi
test -e "$STALE_LOCK" && pass || fail "lock file preserved after release"

# 9f. A live installer's lock is never reclaimed: the waiter times out and
# leaves it intact. The holder must look like an installer process (holder
# liveness checks the command line), so a real sleeper with the installer's
# argv[0] plays the owner.
LIVE_LOCK="$TEMP_DIR/.dlive.zing.lock"
bash -c 'exec -a "$1" sleep 30' holder "utils/install-zing.sh" &
live_holder_pid=$!
printf '%s\n' "$live_holder_pid" > "$LIVE_LOCK"
LIVE_DEST="$TEMP_DIR/dlive"
mkdir -p "$LIVE_DEST"
bash "$INSTALLER" --print-sha256 --version=21 --arch=x64 > "$LIVE_DEST/.zing-sha256"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=2 \
  FAKE_CURL_CALLS="$TEMP_DIR/calls-live-lock" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$LIVE_DEST" 2>&1) || rc=$?
assert_eq 1 "$rc" "live lock makes the waiter time out"
assert_contains "$out" "Timed out waiting for Zing install lock" "live lock timeout message"
assert_eq "$live_holder_pid" "$(cat "$LIVE_LOCK")" "live lock pid preserved"
test -e "$LIVE_LOCK" && pass || fail "live lock file preserved"
kill "$live_holder_pid" 2>/dev/null || true
wait "$live_holder_pid" 2>/dev/null || true
rm -f "$LIVE_LOCK"

# 9g. An ownerless lock file (installer killed between create and its pid
# write) is reclaimed after the 5s grace window
OWNERLESS_LOCK="$TEMP_DIR/.downerless.zing.lock"
: > "$OWNERLESS_LOCK"
OWNERLESS_DEST="$TEMP_DIR/downerless"
CALLS_OWNERLESS="$TEMP_DIR/calls-ownerless"
: > "$CALLS_OWNERLESS"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=60 \
  FAKE_CURL_CALLS="$CALLS_OWNERLESS" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$OWNERLESS_DEST" 2>"$TEMP_DIR/ownerless.err") || rc=$?
assert_eq 0 "$rc" "ownerless lock is reclaimed after the grace window"
assert_eq "$OWNERLESS_DEST" "$out" "ownerless lock install completes"
assert_eq 1 "$(wc -l < "$CALLS_OWNERLESS" | tr -d ' ')" "ownerless lock install downloads the JDK"
# The owner record is released on exit; the lock file itself survives for
# flock holders, and the install's cache marker proves the claim happened.
test -e "$OWNERLESS_LOCK" && pass || fail "lock file preserved after install"
[ -f "$OWNERLESS_DEST/.zing-sha256" ] && pass || fail "install left a cache marker"

# 9h. A stale record LONGER than the new owner's pid is truncated, not
# overwritten in place with trailing leftovers: residual bytes would break
# the last-line ownership check and wedge a free lock until the deadline.
(exit 0) &
dead_long_pid=$!
wait "$dead_long_pid"
LONG_RECORD="9${dead_long_pid}99"   # longer than any real pid
printf '%s\n' "$LONG_RECORD" > "$STALE_LOCK"
touch -t "$(date -v-5M +%Y%m%d%H%M 2>/dev/null || date -d '5 minutes ago' +%Y%m%d%H%M)" "$STALE_LOCK"
CALLS_TRUNC="$TEMP_DIR/calls-trunc-lock"
: > "$CALLS_TRUNC"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=5 \
  FAKE_CURL_CALLS="$CALLS_TRUNC" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$CONC_DEST" 2>"$TEMP_DIR/trunc.err") || rc=$?
assert_eq 0 "$rc" "over-long stale record reclaimed and reused cache"
assert_eq "$CONC_DEST" "$out" "over-long stale record returns dest"
assert_eq 0 "$(wc -l < "$CALLS_TRUNC" | tr -d ' ')" "over-long stale record reused cache without curl"
assert_eq "0" "$(tail -n 1 "$STALE_LOCK")" "over-long stale record rewritten and released"

# 9i. A persistent symlink at the lock path respects the deadline in the
# no-flock loop too (the symlink branch must not skip the timeout check).
ln -sf "$TEMP_DIR/symlink-lock-target" "$STALE_LOCK"
CALLS_SYMLINK="$TEMP_DIR/calls-symlink-lock"
: > "$CALLS_SYMLINK"
rc=0
out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=2 \
  FAKE_CURL_CALLS="$CALLS_SYMLINK" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$CONC_DEST" 2>&1) || rc=$?
assert_eq 1 "$rc" "symlink lock times out within the budget"
assert_contains "$out" "Timed out waiting for Zing install lock" "symlink lock timeout message"
assert_eq 0 "$(wc -l < "$CALLS_SYMLINK" | tr -d ' ')" "symlink lock timeout skips curl"

# 9h-bis. Same symlink deadline on the no-flock path (flock excluded) — the
# no-flock retry must also hit the deadline, not loop indefinitely.
CALLS_SYMLINK_NF="$TEMP_DIR/calls-symlink-noflock"
: > "$CALLS_SYMLINK_NF"
rc=0
# Provide a fake flock that reports unavailable, forcing the no-flock path
# even on Linux CI hosts where /usr/bin/flock exists.
NOFLOCK_BIN="$TEMP_DIR/noflock"
mkdir -p "$NOFLOCK_BIN"
for tool in bash sh dirname basename mktemp rm mv ln chmod printf tail head wc sleep grep sed cat ls stat date env true false ps uname mkdir touch sort awk cut tr find tee; do
  [ -e "/usr/bin/$tool" ] && ln -sf "/usr/bin/$tool" "$NOFLOCK_BIN/$tool" 2>/dev/null
  [ -e "/bin/$tool" ] && ln -sf "/bin/$tool" "$NOFLOCK_BIN/$tool" 2>/dev/null
done
ln -sf "$FAKE_BIN/curl" "$NOFLOCK_BIN/curl" 2>/dev/null
ln -sf "$FAKE_BIN/sha256sum" "$NOFLOCK_BIN/sha256sum" 2>/dev/null
# PATH excludes /usr/bin and /bin entirely: flock (which lives there on
# Linux) is invisible, forcing the no-flock branch. All other tools the
# installer needs are symlinked into NOFLOCK_BIN above.
# Independent 10s timeout: the installer's own deadline may regress without
# producing a test failure (the test hangs instead). A portable timeout shim
# (absolute sleep path, builtin kill/wait) keeps the invocation captured and
# the flock-free PATH intact.
TO_BIN="$TEMP_DIR/tobin"
mkdir -p "$TO_BIN"
cat > "$TO_BIN/timeout" <<'EOF'
#!/bin/sh
lim=$1; shift
# Portable watchdog: no set -m (dash disables job control without a
# controlling terminal) and no kill -- separator (dash's kill builtin
# rejects it). Output goes to a file, so descendants that survive a kill
# cannot hold the capture pipe open; the direct child is TERM-then-KILLed
# and the shim returns once it is gone.
out=${ZING_TIMEOUT_OUT:?ZING_TIMEOUT_OUT must be set}
"$@" > "$out" 2>&1 &
p=$!
( /bin/sleep "$lim"; kill "$p" 2>/dev/null; /bin/sleep 1; kill -9 "$p" 2>/dev/null ) &
w=$!
wait "$p" 2>/dev/null
rc=$?
kill "$w" 2>/dev/null
wait "$w" 2>/dev/null
cat "$out"
exit "$rc"
EOF
chmod +x "$TO_BIN/timeout"
rc=0
out=$(PATH="$TO_BIN:$NOFLOCK_BIN" ZING_TIMEOUT_OUT="$TEMP_DIR/timeout-out" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=2 \
  FAKE_CURL_CALLS="$CALLS_SYMLINK_NF" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  timeout 10 bash "$INSTALLER" --version=21 --arch=x64 --dest="$CONC_DEST" 2>&1) || rc=$?
assert_eq 1 "$rc" "symlink lock times out without flock"
assert_contains "$out" "Timed out waiting for Zing install lock" "symlink no-flock timeout message"
rm -f "$STALE_LOCK"

# 9j. A released (pid 0) record the caller cannot WRITE is still recovered
# without flock: the owner is judged through a read-only descriptor and the
# claim is republished by delete + atomic ln. With flock this must time out
# instead — the kernel lock needs the read-write open, and replacing the
# inode under waiting flock holders would break mutual exclusion.
RO_DEST="$TEMP_DIR/drolock"
rc=0
PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux \
  FAKE_CURL_CALLS="$TEMP_DIR/calls-rolock-1" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$RO_DEST" >/dev/null 2>&1 || rc=$?
assert_eq 0 "$rc" "read-only lock setup install exits 0"
RO_LOCK="$TEMP_DIR/.drolock.zing.lock"
assert_eq "0" "$(tail -n 1 "$RO_LOCK")" "read-only lock setup released the record"
chmod 444 "$RO_LOCK"
if [ -w "$RO_LOCK" ]; then
  # Running as root (or effective capabilities make 0444 writable): the
  # read-only recovery scenario cannot be exercised — skip rather than
  # assert a timeout that will never happen.
  pass "read-only fixture is writable by this user; skipping the timeout case"
elif PATH="$FAKE_BIN:/usr/bin:/bin" command -v flock >/dev/null 2>&1; then
  # The read-write open of a peer's 0444 record fails, but the record is
  # released and the cached JDK is complete: the read-only judge path flocks
  # the inode, sees pid 0, and reuses the cache without writing anything
  # (fs.protected_regular makes the O_CREAT-carrying <> open impossible for
  # another user's lock in a sticky cache, and timing out there would waste
  # a valid install).
  CALLS_ROLOCK="$TEMP_DIR/calls-rolock-2"
  : > "$CALLS_ROLOCK"
  rc=0
  out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=2 \
    FAKE_CURL_CALLS="$CALLS_ROLOCK" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
    FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
    bash "$INSTALLER" --version=21 --arch=x64 --dest="$RO_DEST" 2>&1) || rc=$?
  assert_eq 0 "$rc" "unwritable released lock reuses the cache under flock"
  assert_contains "$out" "Using cached Zing JDK" "flock unwritable released lock reuse message"
  assert_eq 0 "$(wc -l < "$CALLS_ROLOCK" | tr -d ' ')" "flock unwritable released lock reused cache without curl"
else
  CALLS_ROLOCK="$TEMP_DIR/calls-rolock-2"
  : > "$CALLS_ROLOCK"
  rc=0
  out=$(PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=5 \
    FAKE_CURL_CALLS="$CALLS_ROLOCK" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
    FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
    bash "$INSTALLER" --version=21 --arch=x64 --dest="$RO_DEST" 2>"$TEMP_DIR/ro-err") || rc=$?
  assert_eq 0 "$rc" "read-only released lock recovered without flock"
  assert_eq "$RO_DEST" "$out" "read-only released lock returns dest"
  assert_eq 0 "$(wc -l < "$CALLS_ROLOCK" | tr -d ' ')" "read-only released lock reused cache without curl"
fi
chmod 644 "$RO_LOCK" 2>/dev/null || true
rm -f "$RO_LOCK"

# 9k. A setgid shared cache with a restrictive umask publishes a group-readable
# JDK: the publication step grants group read+traverse, so cache-group members
# can use the installed tree (regression: umask 077 published an owner-only tree).
SG_PARENT="$TEMP_DIR/sgcache"
mkdir -p "$SG_PARENT"
chmod g+s "$SG_PARENT"
SG_DEST="$SG_PARENT/jdk21"
rc=0
( umask 077; PATH="$FAKE_BIN:/usr/bin:/bin" ZING_HOST_OS=Linux ZING_DOWNLOAD_BUDGET_SECONDS=5 \
  FAKE_CURL_CALLS="$TEMP_DIR/calls-sg" FAKE_CURL_SCRIPT="$TEMP_DIR/default-curl" \
  FAKE_GOOD_SHA="$GOOD_SHA" FAKE_NOJAVA_SHA="$NOJAVA_SHA" \
  bash "$INSTALLER" --version=21 --arch=x64 --dest="$SG_DEST" 2>"$TEMP_DIR/sg-err" ) || rc=$?
assert_eq 0 "$rc" "setgid cache install with umask 077 succeeds"
# The parent is setgid (the shared-cache precondition the installer keys on).
# GNU coreutils stat (-c '%a') is tried first; BSD stat (/usr/bin/stat -f '%Lp')
# is the fallback — GNU -f means filesystem status, not file mode.
sg_mode_of() {
  local m
  m=$(stat -c '%a' "$1" 2>/dev/null) || m=$(/usr/bin/stat -f '%Lp' "$1" 2>/dev/null) || return 1
  printf '%s' "$m"
}
SG_PARENT_MODE=$(sg_mode_of "$SG_PARENT")
assert_contains "$SG_PARENT_MODE" "2" "setgid cache parent is setgid"
# Published tree: every directory grants group traverse+read and the marker
# grants group read, so a group member can locate and verify the JDK.
SG_DIR_MODE=$(sg_mode_of "$SG_DEST")
SG_MARKER_MODE=$(sg_mode_of "$SG_DEST/.zing-sha256")
SG_GROUP_DIR=$(( 8#$SG_DIR_MODE & 8#050 ))
assert_eq "50" "$(printf '%o' "$SG_GROUP_DIR")" "setgid cache published dir grants group read+traverse"
SG_GROUP_MARKER=$(( 8#$SG_MARKER_MODE & 8#040 ))
assert_eq "40" "$(printf '%o' "$SG_GROUP_MARKER")" "setgid cache marker grants group read"
# The umask is restored after publication: the post-install record and cleanup
# paths keep the caller's original restrictions.
SG_STAGE_LEFT=$(find "$SG_PARENT" -maxdepth 1 -name '.zing-stage.*' | wc -l | tr -d ' ')
assert_eq "0" "$SG_STAGE_LEFT" "setgid cache install removed the private stage"

# 10. Sync check: .github/workflows/cache_java.yml pins match utils/install-zing.sh
CACHE_YML="$SCRIPT_DIR/../../.github/workflows/cache_java.yml"
if [[ -f "$CACHE_YML" ]]; then
  for spec in \
    "17 x64 JAVA_17_ZING_URL" \
    "17 aarch64 JAVA_17_ZING_AARCH64_URL" \
    "21 x64 JAVA_21_ZING_URL" \
    "21 aarch64 JAVA_21_ZING_AARCH64_URL"; do
    read -r ver arch key <<< "$spec"
    want=$(bash "$INSTALLER" --print-url --version="$ver" --arch="$arch")
    got=$(sed -nE "s/^[[:space:]]*${key}[[:space:]]*:[[:space:]]*\"([^\"]+)\".*/\1/p" "$CACHE_YML" | head -n 1)
    assert_eq "$want" "$got" "cache_java.yml $key matches install-zing.sh"
  done
fi

echo "test_install_zing.sh: $TESTS checks, $FAILED failed"
[[ "$FAILED" -eq 0 ]]
