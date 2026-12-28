#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
# Hermetic tests for Zing wiring in functional-tests.sh, run-chaos-harness.sh,
# and reliability/generate-run-json.sh.
# Run with: bash utils/tests/test_zing_ci_wiring.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
REPO_ROOT=$(cd "$SCRIPT_DIR/../.." && pwd)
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
    fail "$label: expected '$needle' in: $haystack"
  fi
}

# --- 1. reliability/generate-run-json.sh parses Zing chaos REASON keys ---
REL_DIR="$TEMP_DIR/rel"
mkdir -p "$REL_DIR/job1" "$REL_DIR/job2"
echo "REASON_profiler_gmalloc_amd64_21_zingXchaos=Chaos harness crashed (RC=134)" > "$REL_DIR/job1/build.env"
echo "REASON_profiler_tracer_tcmalloc_aarch64_21_0_3_temXchaos=OOM" > "$REL_DIR/job2/build.env"
rel_json=$(bash "$REPO_ROOT/.gitlab/reliability/generate-run-json.sh" "$REL_DIR")
python3 - "$rel_json" <<'PY' && pass || fail "generate-run-json.sh Zing chaos summary"
import json, sys
data = json.loads(sys.argv[1])
s = data["summary"]
assert s["total_configs"] == 60, s
assert s["failed"] == 2, s
assert s["passed"] == 58, s
assert any("profiler-gmalloc-amd64-21_zing-chaos" in f for f in s["failures"]), s["failures"]
assert any("profiler_tracer-tcmalloc-aarch64-21_0_3_tem-chaos" in f for f in s["failures"]), s["failures"]
PY

# Env-only dotenv failure (as injected by GitLab reports: dotenv) + dedupe with build.env
EMPTY_REL="$TEMP_DIR/rel-empty"
mkdir -p "$EMPTY_REL"
env_only_json=$(REASON_profiler_gmalloc_amd64_21_zingXchaos="OOM from env" \
  bash "$REPO_ROOT/.gitlab/reliability/generate-run-json.sh" "$EMPTY_REL")
python3 - "$env_only_json" <<'PY' && pass || fail "generate-run-json.sh env-only Zing failure"
import json, sys
s = json.loads(sys.argv[1])["summary"]
assert s["total_configs"] == 60, s
assert s["failed"] == 1, s
assert s["passed"] == 59, s
assert any("profiler-gmalloc-amd64-21_zing-chaos" in f for f in s["failures"]), s["failures"]
PY

dedup_json=$(REASON_profiler_gmalloc_amd64_21_zingXchaos="Duplicate env reason" \
  bash "$REPO_ROOT/.gitlab/reliability/generate-run-json.sh" "$REL_DIR")
python3 - "$dedup_json" <<'PY' && pass || fail "generate-run-json.sh deduplicates file+env REASON keys"
import json, sys
s = json.loads(sys.argv[1])["summary"]
assert s["failed"] == 2, s
assert s["passed"] == 58, s
PY

# --- 2. run-chaos-harness.sh uses install-zing.sh even when HotSpot 21 is on PATH ---
CHAOS_REPO="$TEMP_DIR/chaos-repo"
mkdir -p "$CHAOS_REPO/utils" "$CHAOS_REPO/ddprof-lib/build/libs" "$CHAOS_REPO/ddprof-stresstest/build/libs" "$CHAOS_REPO/bin"
cp "$REPO_ROOT/utils/run-chaos-harness.sh" "$CHAOS_REPO/utils/run-chaos-harness.sh"
chmod +x "$CHAOS_REPO/utils/run-chaos-harness.sh"

# Same-major Ubuntu Java must not satisfy an explicit Zing or Temurin request.
cat > "$CHAOS_REPO/bin/java" <<'EOF'
#!/usr/bin/env bash
if [[ $1 == -XshowSettings:properties ]]; then
  printf '    java.specification.version = %s\n    java.vendor = %s\n' \
    "${TEST_JAVA_MAJOR:-21}" "${TEST_JAVA_VENDOR:-Ubuntu}" >&2
fi
printf 'openjdk version "%s" (%s)\n' "${TEST_JAVA_MAJOR:-21}.0.13.1" "${TEST_JAVA_VENDOR:-Ubuntu}" >&2
EOF
chmod +x "$CHAOS_REPO/bin/java"

# Fake install-zing.sh that records its invocation and provides a fake Zing java.
ZING_FAKE_HOME="$TEMP_DIR/fake-zing-21"
mkdir -p "$ZING_FAKE_HOME/bin"
cat > "$ZING_FAKE_HOME/bin/java" <<'EOF'
#!/usr/bin/env bash
echo 'openjdk version "21.0.9.0.101" 2026-02-10 LTS' >&2
echo 'Zing 64-Bit Tiered VM' >&2
exit 0
EOF
chmod +x "$ZING_FAKE_HOME/bin/java"

ZING_CALLS="$TEMP_DIR/zing-chaos-calls"
cat > "$CHAOS_REPO/utils/install-zing.sh" <<EOF
#!/usr/bin/env bash
echo "\$*" >> "$ZING_CALLS"
echo "$ZING_FAKE_HOME"
EOF
chmod +x "$CHAOS_REPO/utils/install-zing.sh"

# Stop after JDK resolution (no ddprof jar, no CURRENT_VERSION -> clean early FAIL).
out=$(PATH="$CHAOS_REPO/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$CHAOS_REPO/utils/run-chaos-harness.sh" 10 profiler gmalloc 2>&1 || true)
assert_contains "$(cat "$ZING_CALLS")" "--version=21 --dest=$TEMP_DIR/chaos-jdk-dest" "chaos harness calls install-zing.sh despite HotSpot 21 on PATH"
assert_contains "$out" '21.0.9.0.101' "chaos harness activates Zing java on PATH"

# --- 3. Temurin chaos cells reject Ubuntu Java even at the requested major ---
TEMURIN_HOME="$TEMP_DIR/temurin-21"
TEMURIN_TRACE="$TEMP_DIR/temurin-downloads"
export TEMURIN_TRACE
mkdir -p "$TEMURIN_HOME/bin"
cat > "$TEMURIN_HOME/bin/java" <<'EOF'
#!/usr/bin/env bash
if [[ $1 == -XshowSettings:properties ]]; then
  printf '    java.specification.version = %s\n    java.vendor = %s\n' \
    "${TEST_CACHE_MAJOR:-21}" "${TEST_CACHE_VENDOR:-Eclipse Adoptium}" >&2
fi
printf 'openjdk version "%s" (cached Temurin)\n' "${TEST_CACHE_MAJOR:-21}.0.3" >&2
printf 'JAVA_HOME=%s\n' "${JAVA_HOME:-}" >&2
EOF
chmod +x "$TEMURIN_HOME/bin/java"
export TEMURIN_ARCHIVE="$TEMP_DIR/temurin.tar.gz"
tar -czf "$TEMURIN_ARCHIVE" -C "$TEMP_DIR" "${TEMURIN_HOME##*/}"
cat > "$CHAOS_REPO/bin/curl" <<'EOF'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$TEMURIN_TRACE"
[[ $3 == 300 && $4 == https://api.adoptium.net/v3/binary/latest/21/ga/linux/*/jdk/hotspot/normal/eclipse && $5 == -o ]] || exit 90
cp "$TEMURIN_ARCHIVE" "$6"
EOF
chmod +x "$CHAOS_REPO/bin/curl"

run_temurin() {
  PATH="$CHAOS_REPO/bin:/usr/bin:/bin" CURRENT_VERSION='' CHAOS_JDK=21.0.3-tem \
    CHAOS_WORK_DIR="$TEMP_DIR/chaos-work" CHAOS_JDK_DIR="$1" \
    bash "$CHAOS_REPO/utils/run-chaos-harness.sh" 10 profiler gmalloc 2>&1
}

: > "$TEMURIN_TRACE"
out=$(run_temurin "$TEMURIN_HOME" || true)
assert_contains "$out" '(cached Temurin)' 'same-major Ubuntu Java is replaced by cached Temurin'
assert_eq '' "$(<"$TEMURIN_TRACE")" 'valid Temurin cache does not fetch a JDK'
out=$(cd "$TEMP_DIR" && run_temurin "${TEMURIN_HOME##*/}" || true)
assert_contains "$out" "JAVA_HOME=$TEMURIN_HOME" 'relative Temurin cache exports an absolute JAVA_HOME for Gradle'

out=$(TEST_JAVA_VENDOR='Eclipse Adoptium' run_temurin "$TEMP_DIR/unused" || true)
assert_contains "$out" '(Eclipse Adoptium)' 'active Temurin of the requested major is reused'
assert_eq '' "$(<"$TEMURIN_TRACE")" 'matching active Temurin does not fetch a JDK'

out=$(run_temurin "$TEMP_DIR/downloaded" || true)
assert_contains "$(<"$TEMURIN_TRACE")" '/binary/latest/21/ga/linux/' 'no cache provisions Temurin of the requested major'
assert_contains "$out" '(cached Temurin)' 'downloaded Temurin is activated on PATH'

out=$(TEST_CACHE_VENDOR=Ubuntu run_temurin "$TEMURIN_HOME" || true)
assert_contains "$out" 'FAIL:JDK 21.0.3-tem requires Temurin 21' 'same-major Ubuntu Java is rejected in the Temurin cache'
out=$(TEST_CACHE_MAJOR=25 run_temurin "$TEMURIN_HOME" || true)
assert_contains "$out" 'FAIL:JDK 21.0.3-tem requires Temurin 21' 'wrong-major Temurin is rejected in the cache'

printf 'not a tarball' > "$TEMP_DIR/invalid-archive"
out=$(TEMURIN_ARCHIVE="$TEMP_DIR/invalid-archive" run_temurin "$TEMP_DIR/invalid-download" || true)
assert_contains "$out" 'FAIL:JDK 21.0.3-tem could not be unpacked' 'an unreadable archive fails before trying to launch Java'

printf 'not a directory' > "$TEMP_DIR/not-a-directory"
out=$(run_temurin "$TEMP_DIR/not-a-directory" || true)
assert_contains "$out" 'FAIL:JDK 21.0.3-tem could not be unpacked' 'installation cannot proceed when the destination cannot be created'

# --- 4. functional-tests.sh Zing branch (x64 & arm64) and invalid TEST_JVM ---
FUNC_REPO="$TEMP_DIR/func-repo"
mkdir -p "$FUNC_REPO/.gitlab/scripts" "$FUNC_REPO/.github/scripts" "$FUNC_REPO/utils"
cp "$REPO_ROOT/.gitlab/scripts/functional-tests.sh" "$FUNC_REPO/.gitlab/scripts/functional-tests.sh"
chmod +x "$FUNC_REPO/.gitlab/scripts/functional-tests.sh"

cat > "$FUNC_REPO/.gitlab/scripts/includes.sh" <<'EOF'
get_version() { echo "1.0.0-SNAPSHOT"; }
# The functional script's EXIT trap collects artifacts from the host's /tmp.
# Keep artifact moves out of this wiring fixture.
mv() { :; }
EOF

FUNC_ZING_CALLS="$TEMP_DIR/func-zing-calls"
cat > "$FUNC_REPO/utils/install-zing.sh" <<EOF
#!/usr/bin/env bash
echo "\$*" >> "$FUNC_ZING_CALLS"
echo "$ZING_FAKE_HOME"
EOF
chmod +x "$FUNC_REPO/utils/install-zing.sh"

FUNC_RETRY_CALLS="$TEMP_DIR/func-retry-calls"
cat > "$FUNC_REPO/.github/scripts/run_tests_with_retry.sh" <<EOF
#!/usr/bin/env bash
echo "CELL=\$1 JAVA_TEST_HOME=\$JAVA_TEST_HOME ARGS=\$*" >> "$FUNC_RETRY_CALLS"
exit 0
EOF
chmod +x "$FUNC_REPO/.github/scripts/run_tests_with_retry.sh"

# Run x64 + jdk21
: > "$FUNC_ZING_CALLS"; : > "$FUNC_RETRY_CALLS"
(cd "$FUNC_REPO" && JAVA_HOME="$ZING_FAKE_HOME" TARGET=linux-x64 TEST_JDK=21 TEST_JVM=zing \
  bash .gitlab/scripts/functional-tests.sh >/dev/null 2>&1)
assert_contains "$(cat "$FUNC_ZING_CALLS")" "--version=21 --arch=x64 --libc=glibc" "functional-tests x64 calls install-zing.sh"
assert_contains "$(cat "$FUNC_RETRY_CALLS")" "CELL=deb-glibc-21-zing-release-amd64 JAVA_TEST_HOME=$ZING_FAKE_HOME" "functional-tests x64 cell name"
assert_contains "$(cat "$FUNC_RETRY_CALLS")" "-PtestMaxHeap=2048m" "functional-tests Zing sets 2048m heap"

# Run arm64 + jdk17
: > "$FUNC_ZING_CALLS"; : > "$FUNC_RETRY_CALLS"
(cd "$FUNC_REPO" && JAVA_HOME="$ZING_FAKE_HOME" TARGET=linux-arm64 TEST_JDK=17 TEST_JVM=zing \
  bash .gitlab/scripts/functional-tests.sh >/dev/null 2>&1)
assert_contains "$(cat "$FUNC_ZING_CALLS")" "--version=17 --arch=aarch64 --libc=glibc" "functional-tests arm64 calls install-zing.sh"
assert_contains "$(cat "$FUNC_RETRY_CALLS")" "CELL=deb-glibc-17-zing-release-aarch64 JAVA_TEST_HOME=$ZING_FAKE_HOME" "functional-tests arm64 cell name"

# Reject unknown TEST_JVM
rc=0
out=$(cd "$FUNC_REPO" && JAVA_HOME="$ZING_FAKE_HOME" TARGET=linux-x64 TEST_JDK=21 TEST_JVM=bogus \
  bash .gitlab/scripts/functional-tests.sh 2>&1) || rc=$?
assert_eq 1 "$rc" "functional-tests rejects unknown TEST_JVM"
assert_contains "$out" "Unsupported TEST_JVM: bogus" "functional-tests unknown TEST_JVM message"

# --- 5. GitLab Zing jobs exempt cdn.azul.com from Fabric Egress Gateway ---
for yml in \
  ".gitlab/build-deploy/.gitlab-ci.yml" \
  ".gitlab/dd-trace-integration/.gitlab-ci.yml" \
  ".gitlab/reliability/.gitlab-ci.yml" \
  ".gitlab/reliability/pr-child.gitlab-ci.yml"; do
  grep -q 'beta.fabric.datadoghq.com/no-proxy-additions=cdn.azul.com' "$REPO_ROOT/$yml" \
    && pass || fail "$yml missing cdn.azul.com Fabric no-proxy annotation"
done

# --- 6. GitHub Actions glibc matrices exclude unsupported Zing x sanitizer combos ---
python3 - "$REPO_ROOT/.github/workflows/test_workflow.yml" <<'PY' && pass || fail "test_workflow.yml excludes Zing sanitizers"
import sys, yaml
with open(sys.argv[1]) as f:
    wf = yaml.safe_load(f)
want = {(v, c) for v in ("17-zing", "21-zing") for c in ("asan", "tsan")}
for job in ("test-linux-glibc-amd64", "test-linux-glibc-aarch64"):
    excl = wf["jobs"][job]["strategy"]["matrix"].get("exclude", [])
    got = {(e.get("java_version"), e.get("config")) for e in excl}
    assert want <= got, f"{job}: missing {want - got}"
PY

# --- 7. Zing integration quarantine is signature-narrow ---
QT="$REPO_ROOT/.gitlab/dd-trace-integration/quarantine.txt"
for cell in glibc-x64-zing glibc-arm64-zing; do
  for scenario in profiler-only tracer-profiler; do
    grep -qE "^${cell}-jdk\*/${scenario} \| PROF-17119 \| [0-9-]+ \| [0-9-]+ \| [^|]+ \| " "$QT" \
      && pass || fail "quarantine.txt missing signature entry ${cell}-jdk*/${scenario}"
  done
done
! grep -qE '^glibc-\*-zing' "$QT" && pass || fail "quarantine.txt still has a broad glibc-*-zing entry"

# --- 8. Reliability consumers roll chaos reasons up through chaos:summary ---
for yml in ".gitlab/reliability/.gitlab-ci.yml" ".gitlab/reliability/pr-child.gitlab-ci.yml"; do
  grep -q '^chaos:summary:' "$REPO_ROOT/$yml" \
    && pass || fail "$yml missing chaos:summary aggregator"
done
# The aggregator pulls both chaos matrices; the consumers must list only it.
grep -A 6 '^chaos:summary:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep 'job: reliability-chaos-amd64' >/dev/null \
  && pass || fail "chaos:summary must need the chaos matrix jobs"
if grep -A 16 '^notify-slack:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep 'chaos:summary' >/dev/null \
  && ! grep -A 16 '^notify-slack:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep 'reliability-chaos' >/dev/null \
  && grep -A 18 '^publish-reliability-gh-pages:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep 'chaos:summary' >/dev/null \
  && ! grep -A 18 '^publish-reliability-gh-pages:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep 'reliability-chaos' >/dev/null \
  && grep -A 20 '^post-reliability-pr-comment:' "$REPO_ROOT/.gitlab/reliability/pr-child.gitlab-ci.yml" | grep 'chaos:summary' >/dev/null \
  && ! grep -A 20 '^post-reliability-pr-comment:' "$REPO_ROOT/.gitlab/reliability/pr-child.gitlab-ci.yml" | grep 'reliability-chaos' >/dev/null; then
  pass
else
  fail "reliability consumers must need chaos:summary instead of both chaos matrices"
fi

echo "test_zing_ci_wiring.sh: $TESTS checks, $FAILED failed"
[[ "$FAILED" -eq 0 ]]
