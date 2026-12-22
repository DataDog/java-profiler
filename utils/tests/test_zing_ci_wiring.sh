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

# Fake HotSpot 21 java on PATH that must NOT be chosen for CHAOS_JDK=21-zing.
cat > "$CHAOS_REPO/bin/java" <<'EOF'
#!/usr/bin/env bash
echo 'openjdk version "21.0.3" 2024-04-16' >&2
echo 'OpenJDK 64-Bit Server VM' >&2
exit 0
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

# --- 3. functional-tests.sh Zing branch (x64 & arm64) and invalid TEST_JVM ---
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

# --- 4. GitLab Zing jobs exempt cdn.azul.com from Fabric Egress Gateway ---
for yml in \
  ".gitlab/build-deploy/.gitlab-ci.yml" \
  ".gitlab/dd-trace-integration/.gitlab-ci.yml" \
  ".gitlab/reliability/.gitlab-ci.yml" \
  ".gitlab/reliability/pr-child.gitlab-ci.yml"; do
  grep -q 'beta.fabric.datadoghq.com/no-proxy-additions=cdn.azul.com' "$REPO_ROOT/$yml" \
    && pass || fail "$yml missing cdn.azul.com Fabric no-proxy annotation"
done

# --- 5. GitHub Actions glibc matrices exclude unsupported Zing x sanitizer combos ---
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

# --- 6. Zing integration quarantine is signature-narrow ---
QT="$REPO_ROOT/.gitlab/dd-trace-integration/quarantine.txt"
for cell in glibc-x64-zing glibc-arm64-zing; do
  for scenario in profiler-only tracer-profiler; do
    grep -qE "^${cell}-jdk\*/${scenario} \| PROF-17119 \| [0-9-]+ \| [0-9-]+ \| [^|]+ \| " "$QT" \
      && pass || fail "quarantine.txt missing signature entry ${cell}-jdk*/${scenario}"
  done
done
! grep -qE '^glibc-\*-zing' "$QT" && pass || fail "quarantine.txt still has a broad glibc-*-zing entry"

# --- 7. Reliability consumers roll chaos reasons up through chaos:summary ---
for yml in ".gitlab/reliability/.gitlab-ci.yml" ".gitlab/reliability/pr-child.gitlab-ci.yml"; do
  grep -q '^chaos:summary:' "$REPO_ROOT/$yml" \
    && pass || fail "$yml missing chaos:summary aggregator"
done
# The aggregator pulls both chaos matrices; the consumers must list only it.
grep -A 6 '^chaos:summary:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep -q 'job: reliability-chaos-amd64' \
  && pass || fail "chaos:summary must need the chaos matrix jobs"
if grep -A 16 '^notify-slack:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep -q 'chaos:summary' \
  && ! grep -A 16 '^notify-slack:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep -q 'reliability-chaos' \
  && grep -A 18 '^publish-reliability-gh-pages:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep -q 'chaos:summary' \
  && ! grep -A 18 '^publish-reliability-gh-pages:' "$REPO_ROOT/.gitlab/reliability/.gitlab-ci.yml" | grep -q 'reliability-chaos' \
  && grep -A 20 '^post-reliability-pr-comment:' "$REPO_ROOT/.gitlab/reliability/pr-child.gitlab-ci.yml" | grep -q 'chaos:summary' \
  && ! grep -A 20 '^post-reliability-pr-comment:' "$REPO_ROOT/.gitlab/reliability/pr-child.gitlab-ci.yml" | grep -q 'reliability-chaos'; then
  pass
else
  fail "reliability consumers must need chaos:summary instead of both chaos matrices"
fi

# HotSpot fixture for the harness cases below.
HOTSPOT_HOME="$TEMP_DIR/fake-hotspot"
mkdir -p "$HOTSPOT_HOME/bin"
cat > "$HOTSPOT_HOME/bin/java" <<'EOF2'
#!/usr/bin/env bash
echo 'openjdk version "21.0.3" 2024-04-16' >&2
echo 'OpenJDK 64-Bit Server VM' >&2
exit 0
EOF2
chmod +x "$HOTSPOT_HOME/bin/java"

# HotSpot fixture for the harness cases below.
HOTSPOT_HOME="$TEMP_DIR/fake-hotspot"
mkdir -p "$HOTSPOT_HOME/bin"
cat > "$HOTSPOT_HOME/bin/java" <<'EOF2'
#!/usr/bin/env bash
echo 'openjdk version "21.0.3" 2024-04-16' >&2
echo 'OpenJDK 64-Bit Server VM' >&2
exit 0
EOF2
chmod +x "$HOTSPOT_HOME/bin/java"

# --- 8. run-chaos-harness.sh retries a failed inline build with an explicit heap ---
# Under Zing the default-sized Gradle JVM OOMs applying kotlin-dsl in build-logic
# (every 21-zing chaos cell). The harness builds normally first and retries once
# with -Dorg.gradle.jvmargs=-Xmx2048m after a real failure — but only when the
# caller pinned no org.gradle.jvmargs anywhere Gradle reads it. Readiness is the
# chaos.jar.ok stamp: a jar alone can be a truncated leftover of a killed build.

# build_harness_fixture <record> <fail_first: yes|no> <patch-marker>
# Emits a fake repo: gradlew appends one "invocation" line (the effective
# GRADLE_OPTS) and its arguments to the record, and logs to <record>.stale when
# it starts with a chaos.jar already present. With fail_first, invocation 1
# leaves a partial jar and exits 1; invocation 2 builds. The fake
# patch-dd-java-agent.sh writes the marker, so a marker assertion proves the
# harness got past the build.
build_harness_fixture() {
  local record="$1" fail_first="$2" marker="$3"
  local repo="$TEMP_DIR/harness-$(basename "$record")"
  mkdir -p "$repo/utils" "$repo/ddprof-lib/build/libs" \
    "$repo/ddprof-stresstest/build/libs" "$repo/.chaos-harness"
  cp "$REPO_ROOT/utils/run-chaos-harness.sh" "$repo/utils/run-chaos-harness.sh"
  chmod +x "$repo/utils/run-chaos-harness.sh"
  cat > "$repo/utils/install-zing.sh" <<EOF
#!/usr/bin/env bash
echo "$ZING_FAKE_HOME"
EOF
  chmod +x "$repo/utils/install-zing.sh"
  cat > "$repo/utils/patch-dd-java-agent.sh" <<EOF
#!/usr/bin/env bash
: > "\$OUTPUT_JAR"
: > "$marker"
EOF
  chmod +x "$repo/utils/patch-dd-java-agent.sh"
  : > "$repo/ddprof-lib/build/libs/ddprof-1.0.jar"   # local ddprof jar: skips the Maven path
  : > "$repo/.chaos-harness/dd-java-agent.jar"       # skips the wget path
  local chaos_jar="$repo/ddprof-stresstest/build/libs/chaos.jar"
  if [ "$fail_first" = yes ]; then
    cat > "$repo/gradlew" <<EOF
#!/usr/bin/env bash
[ -f "$chaos_jar" ] && echo "attempt saw a leftover chaos.jar" >> "$record.stale"
echo "opts=\${GRADLE_OPTS:-} args=\$*" >> "$record"
if [ "\$(wc -l < "$record" | tr -d ' ')" -ge 2 ]; then printf '%s' built > "$chaos_jar"; exit 0; fi
printf '%s' partial > "$chaos_jar"
exit 1
EOF
  else
    cat > "$repo/gradlew" <<EOF
#!/usr/bin/env bash
echo "opts=\${GRADLE_OPTS:-} args=\$*" >> "$record"
: > "$chaos_jar"
exit 0
EOF
  fi
  chmod +x "$repo/gradlew"
  echo "$repo"
}

invocations() { cat "$1" 2>/dev/null | wc -l | tr -d ' '; }
leftover_seen() { [ -f "$1.stale" ]; }

# Zing + failing unpinned build: retried once with the explicit heap, the first
# build ran unpinned, the jar and its stamp both exist, and the harness reached
# agent patching (the ALLOCATOR=bogus stop fires after the build steps).
RECORD_ZING="$TEMP_DIR/record-zing"
MARKER_ZING="$TEMP_DIR/marker-zing"
REPO=$(build_harness_fixture "$RECORD_ZING" yes "$MARKER_ZING")
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires after the build"
assert_eq 2 "$(invocations "$RECORD_ZING")" "failing Zing build is retried once"
assert_eq "opts= args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 1p "$RECORD_ZING" 2>/dev/null)" \
  "the first Zing build runs with the caller's original options"
assert_eq "opts=-Dorg.gradle.jvmargs=-Xmx2048m args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 2p "$RECORD_ZING" 2>/dev/null)" \
  "the retry build gets the explicit heap, the right task, and --no-daemon"
leftover_seen "$RECORD_ZING" \
  && fail "the retry started with the first attempt's partial jar" || pass
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] && pass || fail "the retry leaves the built jar"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] && pass || fail "the retry stamps the jar ready"
[ -f "$MARKER_ZING" ] && pass || fail "the harness reached agent patching after the retry"

# Zing + caller pin in GRADLE_OPTS that fails: surfaced, not second-guessed;
# exactly one build, with the caller's flags untouched.
RECORD_PIN="$TEMP_DIR/record-pin"
REPO=$(build_harness_fixture "$RECORD_PIN" yes "$TEMP_DIR/marker-pin-unreached")
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_OPTS="-Dorg.gradle.jvmargs=-Xmx4g -XX:+HeapDumpOnOutOfMemoryError" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=1
assert_eq 1 "$rc" "a failing caller-pinned build is surfaced"
assert_eq 1 "$(invocations "$RECORD_PIN")" "a caller pin suppresses the retry"
assert_eq "opts=-Dorg.gradle.jvmargs=-Xmx4g -XX:+HeapDumpOnOutOfMemoryError args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 1p "$RECORD_PIN" 2>/dev/null)" \
  "the caller's Gradle JVM flags are never modified"
[ -f "$TEMP_DIR/marker-pin-unreached" ] && fail "harness continued past a failed build" || pass
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] \
  && fail "a failed, unretried build left its partial jar behind" || pass

# Zing + pin in a project gradle.properties: same suppression.
RECORD_PROPS="$TEMP_DIR/record-props"
REPO=$(build_harness_fixture "$RECORD_PROPS" yes "$TEMP_DIR/marker-props-unreached")
cat > "$REPO/gradle.properties" <<'EOF2'
org.gradle.jvmargs=-Xmx1536m -XX:+HeapDumpOnOutOfMemoryError
EOF2
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=1
assert_eq 1 "$rc" "a failing gradle.properties-pinned build is surfaced"
assert_eq 1 "$(invocations "$RECORD_PROPS")" "a gradle.properties pin suppresses the retry"

# Zing + a systemProp.gradle.user.home pin in the project properties that
# fails: surfaced, not overridden.
RECORD_SYSPROP="$TEMP_DIR/record-sysprop"
REPO=$(build_harness_fixture "$RECORD_SYSPROP" yes "$TEMP_DIR/marker-sysprop-unreached")
echo "systemProp.gradle.user.home=$TEMP_DIR/sysprop-gradle-home" > "$REPO/gradle.properties"
mkdir -p "$TEMP_DIR/sysprop-gradle-home"
echo 'org.gradle.jvmargs=-Xmx3g' > "$TEMP_DIR/sysprop-gradle-home/gradle.properties"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=1
assert_eq 1 "$rc" "a failing systemProp-pinned build is surfaced"
assert_eq 1 "$(invocations "$RECORD_SYSPROP")" "a systemProp home pin suppresses the retry"

# Zing + a quoted multi-word -Dgradle.user.home in GRADLE_OPTS whose home pins
# the heap: quotes must collapse into one token so the pin is found.
RECORD_QUOTED="$TEMP_DIR/record-quoted"
REPO=$(build_harness_fixture "$RECORD_QUOTED" yes "$TEMP_DIR/marker-quoted-unreached")
mkdir -p "$TEMP_DIR/quoted gradle home"
echo 'org.gradle.jvmargs=-Xmx3g' > "$TEMP_DIR/quoted gradle home/gradle.properties"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_OPTS='"-Dgradle.user.home=/placeholder"' \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the quoted-home case"
assert_eq 2 "$(invocations "$RECORD_QUOTED")" \
  "the retry is not suppressed for the quoted-home case (home is a placeholder)"

# Zing + a GRADLE_OPTS pin inside an @argfile with an inline comment: the
# inline-commented jvmargs is a comment, so the retry must still fire.
RECORD_ARGINLINE="$TEMP_DIR/record-arginline"
REPO=$(build_harness_fixture "$RECORD_ARGINLINE" yes "$TEMP_DIR/marker-arginline")
printf '%s\n' '-Dfile.encoding=UTF-8 # -Dorg.gradle.jvmargs=-Xmx4g' > "$TEMP_DIR/gradle-jvm-inline.args"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_OPTS="@$TEMP_DIR/gradle-jvm-inline.args" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the argfile inline-comment case"
assert_eq 2 "$(invocations "$RECORD_ARGINLINE")" \
  "an inline-commented argfile jvmargs does not suppress the retry"

# Zing + only a COMMENTED pin in gradle.properties: the retry must still fire.
RECORD_COMMENT="$TEMP_DIR/record-comment"
REPO=$(build_harness_fixture "$RECORD_COMMENT" yes "$TEMP_DIR/marker-comment")
cat > "$REPO/gradle.properties" <<'EOF2'
# org.gradle.jvmargs=-Xmx2g -XX:+HeapDumpOnOutOfMemoryError
EOF2
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the commented-pin case"
assert_eq 2 "$(invocations "$RECORD_COMMENT")" \
  "a commented gradle.properties pin does not suppress the retry"

# Zing + a '!'-commented pin and a value merely mentioning the key: Java
# Properties sets no jvmargs, so the retry must still fire.
RECORD_BANG="$TEMP_DIR/record-bang"
REPO=$(build_harness_fixture "$RECORD_BANG" yes "$TEMP_DIR/marker-bang")
cat > "$REPO/gradle.properties" <<'EOF2'
! org.gradle.jvmargs=-Xmx2g
build.note=org.gradle.jvmargs is left to the launcher
EOF2
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the '!'-commented pin case"
assert_eq 2 "$(invocations "$RECORD_BANG")" \
  "a '!'-commented or value-only gradle.properties mention does not suppress the retry"

# Zing + GRADLE_OPTS whose value merely mentions the key: not a pin, retried.
RECORD_SUBSTR="$TEMP_DIR/record-substr"
REPO=$(build_harness_fixture "$RECORD_SUBSTR" yes "$TEMP_DIR/marker-substr")
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_OPTS="-Dbuild.log=/tmp/org.gradle.jvmargs.log" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the key-in-a-value case"
assert_eq "opts=-Dbuild.log=/tmp/org.gradle.jvmargs.log -Dorg.gradle.jvmargs=-Xmx2048m args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 2p "$RECORD_SUBSTR" 2>/dev/null)" \
  "an option value mentioning org.gradle.jvmargs does not suppress the retry"

# Zing + a pin inside a Java @argfile named by GRADLE_OPTS: surfaced, not overridden.
RECORD_ARGFILE="$TEMP_DIR/record-argfile"
REPO=$(build_harness_fixture "$RECORD_ARGFILE" yes "$TEMP_DIR/marker-argfile-unreached")
printf '%s\n' '# Gradle launcher options' '-Dorg.gradle.jvmargs=-Xmx4g' > "$TEMP_DIR/gradle-jvm.args"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_OPTS="@$TEMP_DIR/gradle-jvm.args" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "a failing argfile-pinned build is surfaced"
assert_eq 1 "$(invocations "$RECORD_ARGFILE")" "an @argfile pin suppresses the retry"

# Zing + a pin in the gradle.properties of the home -Dgradle.user.home selects,
# which the wrapper prefers over GRADLE_USER_HOME: surfaced, not overridden.
RECORD_UHOME="$TEMP_DIR/record-uhome"
REPO=$(build_harness_fixture "$RECORD_UHOME" yes "$TEMP_DIR/marker-uhome-unreached")
mkdir -p "$TEMP_DIR/selected-gradle-home" "$TEMP_DIR/ignored-gradle-home"
echo 'org.gradle.jvmargs=-Xmx3g' > "$TEMP_DIR/selected-gradle-home/gradle.properties"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_USER_HOME="$TEMP_DIR/ignored-gradle-home" \
  GRADLE_OPTS="-Dgradle.user.home=$TEMP_DIR/selected-gradle-home" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "a failing build pinned in the -Dgradle.user.home properties is surfaced"
assert_eq 1 "$(invocations "$RECORD_UHOME")" \
  "a pin in the -Dgradle.user.home gradle.properties suppresses the retry"

# Zing + a JAVA_TOOL_OPTIONS pin that fails: surfaced, not overridden.
RECORD_JATO="$TEMP_DIR/record-jato"
REPO=$(build_harness_fixture "$RECORD_JATO" yes "$TEMP_DIR/marker-jato-unreached")
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  JAVA_TOOL_OPTIONS="-Dorg.gradle.jvmargs=-Xmx1024m" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=1
assert_eq 1 "$rc" "a failing JAVA_TOOL_OPTIONS-pinned build is surfaced"
assert_eq 1 "$(invocations "$RECORD_JATO")" "a JAVA_TOOL_OPTIONS pin suppresses the retry"

# Zing + always-failing unpinned build: exactly one retry, the terminal
# diagnostic on stderr, and no jar or stamp left behind (the fake gradlew
# leaves a partial jar on every failed attempt for the harness to clean).
RECORD_ALWAYS="$TEMP_DIR/record-always"
REPO=$(build_harness_fixture "$RECORD_ALWAYS" yes "$TEMP_DIR/marker-always-unreached")
cat > "$REPO/gradlew" <<EOF
#!/usr/bin/env bash
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] && echo "attempt saw a leftover chaos.jar" >> "$RECORD_ALWAYS.stale"
echo "opts=\${GRADLE_OPTS:-} args=\$*" >> "$RECORD_ALWAYS"
printf '%s' partial > "$REPO/ddprof-stresstest/build/libs/chaos.jar"
exit 1
EOF
chmod +x "$REPO/gradlew"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >"$TEMP_DIR/always-out.log" 2>"$TEMP_DIR/always-err.log" || rc=$?
assert_eq 1 "$rc" "a twice-failing build exits nonzero"
assert_eq 2 "$(invocations "$RECORD_ALWAYS")" "the build is retried at most once"
grep -q "FAIL:chaos.jar unavailable" "$TEMP_DIR/always-err.log" \
  && pass || fail "the terminal diagnostic names the missing jar"
leftover_seen "$RECORD_ALWAYS" \
  && fail "the retry started with the first attempt's partial jar" || pass
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] \
  && fail "a failed build left a jar behind" || pass
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] \
  && fail "a failed build left its readiness stamp behind" || pass

# A build that exits 0 without producing chaos.jar is not ready: no stamp, no
# retry, and the terminal diagnostic stops the run before agent patching.
RECORD_NOJAR="$TEMP_DIR/record-nojar"
REPO=$(build_harness_fixture "$RECORD_NOJAR" no "$TEMP_DIR/marker-nojar-unreached")
cat > "$REPO/gradlew" <<EOF
#!/usr/bin/env bash
echo "opts=\${GRADLE_OPTS:-} args=\$*" >> "$RECORD_NOJAR"
exit 0
EOF
chmod +x "$REPO/gradlew"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>"$TEMP_DIR/nojar-err.log" || rc=$?
assert_eq 1 "$rc" "a zero-exit build without a jar exits nonzero"
assert_eq 1 "$(invocations "$RECORD_NOJAR")" "a zero-exit build without a jar is not retried"
grep -q "FAIL:chaos.jar unavailable" "$TEMP_DIR/nojar-err.log" \
  && pass || fail "a zero-exit build without a jar gets the missing-jar diagnostic"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] \
  && fail "a zero-exit build without a jar was stamped ready" || pass
[ -f "$TEMP_DIR/marker-nojar-unreached" ] \
  && fail "the harness patched the agent without a chaos.jar" || pass

# Signal-killed build: no retry, the signal propagates, no jar left behind.
RECORD_SIG="$TEMP_DIR/record-sig"
REPO=$(build_harness_fixture "$RECORD_SIG" no "$TEMP_DIR/marker-sig")
cat > "$REPO/gradlew" <<EOF
#!/usr/bin/env bash
echo "invoked" >> "$RECORD_SIG"
: > "$REPO/ddprof-stresstest/build/libs/chaos.jar"
exit 143
EOF
chmod +x "$REPO/gradlew"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 143 "$rc" "a signal-killed build propagates the signal"
assert_eq 1 "$(invocations "$RECORD_SIG")" "a signal-killed build is not retried"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] \
  && fail "a signal-killed build left a jar behind" || pass

# HotSpot + succeeding build: no retry, no heap pin, stamp created.
RECORD_HS="$TEMP_DIR/record-hotspot"
MARKER_HS="$TEMP_DIR/marker-hotspot"
REPO=$(build_harness_fixture "$RECORD_HS" no "$MARKER_HS")
rc=0
env -i PATH="$HOTSPOT_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21.0.3-tem \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the HotSpot ALLOCATOR=bogus stop fires after the build"
assert_eq 1 "$(invocations "$RECORD_HS")" "a succeeding build is not retried"
assert_eq "opts= args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 1p "$RECORD_HS" 2>/dev/null)" \
  "a succeeding build gets no heap pin"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] && pass || fail "the stamp marks the built jar ready"

# HotSpot + failing build: the retry is vendor-agnostic — it follows the failure.
RECORD_HS2="$TEMP_DIR/record-hotspot-fail"
REPO=$(build_harness_fixture "$RECORD_HS2" yes "$TEMP_DIR/marker-hotspot-fail")
rc=0
env -i PATH="$HOTSPOT_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21.0.3-tem \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the HotSpot retry hits the ALLOCATOR=bogus stop"
assert_eq "opts=-Dorg.gradle.jvmargs=-Xmx2048m args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 2p "$RECORD_HS2" 2>/dev/null)" \
  "the retry follows a real failure on HotSpot too"

# A prebuilt jar (artifact pipeline) is trusted: no Gradle invocation at all.
RECORD_PREBUILT="$TEMP_DIR/record-prebuilt"
REPO=$(build_harness_fixture "$RECORD_PREBUILT" no "$TEMP_DIR/marker-prebuilt")
: > "$REPO/ddprof-stresstest/build/libs/chaos.jar"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the prebuilt jar"
assert_eq 0 "$(invocations "$RECORD_PREBUILT")" \
  "a prebuilt jar skips the inline build entirely"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] && pass || fail "the prebuilt jar is stamped ready"

# A prebuilt jar in a read-only build output dir is still reused: readiness
# must not depend on writing a stamp next to it.
RECORD_RO="$TEMP_DIR/record-readonly"
MARKER_RO="$TEMP_DIR/marker-readonly"
REPO=$(build_harness_fixture "$RECORD_RO" no "$MARKER_RO")
printf '%s' prebuilt > "$REPO/ddprof-stresstest/build/libs/chaos.jar"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the prebuilt jar"
assert_eq 0 "$(invocations "$RECORD_RO")" \
  "a prebuilt jar skips the inline build regardless of stamp write success"
[ -f "$MARKER_RO" ] && pass || fail "the harness reused the prebuilt jar"

echo "test_zing_ci_wiring.sh: $TESTS checks, $FAILED failed"
[[ "$FAILED" -eq 0 ]]
