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

# The fake HotSpot from the JDK-resolution case also serves the retry cases.
HOTSPOT_HOME="$CHAOS_REPO"

# --- 8. run-chaos-harness.sh retries a failed inline build with an explicit heap ---
# The first attempt uses caller options; the retry overrides org.gradle.jvmargs.
# A prebuilt JAR without a readiness stamp is validated before reuse.
VALID_CHAOS_JAR="$TEMP_DIR/valid-chaos.jar"
python3 - "$VALID_CHAOS_JAR" <<'PY'
import sys, zipfile
with zipfile.ZipFile(sys.argv[1], "w") as archive:
    archive.writestr("META-INF/MANIFEST.MF", "Manifest-Version: 1.0\n\n")
PY

# build_harness_fixture <record> <build_mode: yes|no|project-pin> <patch-marker>
# gradlew records options and args, and flags a leftover JAR or stamp.
# The patch marker proves the harness got past the build.
build_harness_fixture() {
  local record="$1" build_mode="$2" marker="$3"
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
  cat > "$repo/gradlew" <<EOF
#!/usr/bin/env bash
[ -f "$chaos_jar" ] && echo "attempt saw a leftover chaos.jar" >> "$record.stale"
[ -f "$chaos_jar.ok" ] && echo "attempt saw a leftover stamp" >> "$record.stamp-stale"
echo "opts=\${GRADLE_OPTS:-} args=\$*" >> "$record"
case "$build_mode" in
  yes)
    if [ "\$(wc -l < "$record" | tr -d ' ')" -eq 1 ]; then
      printf '%s' partial > "$chaos_jar"
      exit 1
    fi
    ;;
  project-pin)
    effective=\$(sed -n 's/^\(systemProp\.\)\{0,1\}org\.gradle\.jvmargs=//p' gradle.properties | tail -1)
    for opt in \${GRADLE_OPTS:-}; do
      case "\$opt" in -Dorg.gradle.jvmargs=*) effective=\${opt#*=} ;; esac
    done
    for arg in "\$@"; do
      case "\$arg" in -Dorg.gradle.jvmargs=*) effective=\${arg#*=} ;; esac
    done
    printf '%s\n' "\$effective" >> "$record.jvmargs"
    [ "\$effective" = -Xmx2048m ] || exit 1
    ;;
esac
cp "$VALID_CHAOS_JAR" "$chaos_jar"
EOF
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
assert_eq "opts= args=:ddprof-stresstest:chaosJar -q --no-daemon -Dorg.gradle.jvmargs=-Xmx2048m" \
  "$(sed -n 2p "$RECORD_ZING" 2>/dev/null)" \
  "the retry build gets the explicit heap, the right task, and --no-daemon"
leftover_seen "$RECORD_ZING" \
  && fail "the retry started with the first attempt's partial jar" || pass
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] && pass || fail "the retry leaves the built jar"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] && pass || fail "the retry stamps the jar ready"
[ -f "$MARKER_ZING" ] && pass || fail "the harness reached agent patching after the retry"

# A caller org.gradle.jvmargs pin is overridden by the retry BY DESIGN — the
# first build with that configuration already failed. The override rides the
# Gradle command line, which beats property, systemProp.* and GRADLE_OPTS pins;
# the caller's GRADLE_OPTS itself is left untouched.
RECORD_PIN="$TEMP_DIR/record-pin"
REPO=$(build_harness_fixture "$RECORD_PIN" yes "$TEMP_DIR/marker-pin")
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  GRADLE_OPTS="-Dorg.gradle.jvmargs=-Xmx4g -XX:+HeapDumpOnOutOfMemoryError" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >"$TEMP_DIR/pin-out.log" 2>"$TEMP_DIR/pin-err.log" || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires after the overridden retry"
assert_eq 2 "$(invocations "$RECORD_PIN")" "a failed build is retried despite a caller pin"
assert_eq "opts=-Dorg.gradle.jvmargs=-Xmx4g -XX:+HeapDumpOnOutOfMemoryError args=:ddprof-stresstest:chaosJar -q --no-daemon" \
  "$(sed -n 1p "$RECORD_PIN" 2>/dev/null)" \
  "the first attempt gets the caller's pin unchanged"
assert_eq "opts=-Dorg.gradle.jvmargs=-Xmx4g -XX:+HeapDumpOnOutOfMemoryError args=:ddprof-stresstest:chaosJar -q --no-daemon -Dorg.gradle.jvmargs=-Xmx2048m" \
  "$(sed -n 2p "$RECORD_PIN" 2>/dev/null)" \
  "the retry passes the 2 GiB heap as a Gradle argument, leaving GRADLE_OPTS untouched"
grep -q "overrides any caller org.gradle.jvmargs" "$TEMP_DIR/pin-err.log" \
  && pass || fail "the retry logs that it overrides caller jvmargs"

# A project gradle.properties pin is overridden the same way.
RECORD_PROPS="$TEMP_DIR/record-props"
MARKER_PROPS="$TEMP_DIR/marker-props"
REPO=$(build_harness_fixture "$RECORD_PROPS" project-pin "$MARKER_PROPS")
echo 'org.gradle.jvmargs=-Xmx1536m' > "$REPO/gradle.properties"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires after the properties-pinned retry"
assert_eq 2 "$(invocations "$RECORD_PROPS")" "a gradle.properties pin does not block the retry"
assert_eq $'-Xmx1536m\n-Xmx2048m' "$(cat "$RECORD_PROPS.jvmargs" 2>/dev/null || true)" \
  "the first attempt uses the project pin and the retry overrides it"
[ -f "$MARKER_PROPS" ] && pass || fail "the properties-pinned retry reaches agent patching"

# A systemProp.org.gradle.jvmargs pin (system-property form) is overridden the
# same way: the command-line -D wins over gradle.properties systemProp entries.
RECORD_SYSPROP="$TEMP_DIR/record-sysprop"
MARKER_SYSPROP="$TEMP_DIR/marker-sysprop"
REPO=$(build_harness_fixture "$RECORD_SYSPROP" project-pin "$MARKER_SYSPROP")
echo 'systemProp.org.gradle.jvmargs=-Xmx768m' > "$REPO/gradle.properties"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires after the systemProp-pinned retry"
assert_eq 2 "$(invocations "$RECORD_SYSPROP")" "a systemProp.* pin does not block the retry"
assert_eq $'-Xmx768m\n-Xmx2048m' "$(cat "$RECORD_SYSPROP.jvmargs" 2>/dev/null || true)" \
  "the first attempt uses the systemProp pin and the retry overrides it"
[ -f "$MARKER_SYSPROP" ] && pass || fail "the systemProp-pinned retry reaches agent patching"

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

# Cleanup failure is terminal even when a retry would exit 0 without a JAR.
RECORD_DISCARD="$TEMP_DIR/record-discard"
MARKER_DISCARD="$TEMP_DIR/marker-discard"
REPO=$(build_harness_fixture "$RECORD_DISCARD" yes "$MARKER_DISCARD")
mkdir "$REPO/bin"
cat > "$REPO/gradlew" <<EOF
#!/usr/bin/env bash
echo invoked >> "$RECORD_DISCARD"
[ -n "\${GRADLE_OPTS:-}" ] && exit 0
printf '%s' partial > "$REPO/ddprof-stresstest/build/libs/chaos.jar"
exit 1
EOF
cat > "$REPO/bin/rm" <<EOF
#!/usr/bin/env bash
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] && exit 1
exec /bin/rm "\$@"
EOF
chmod +x "$REPO/gradlew" "$REPO/bin/rm"
rc=0
out=$(env -i PATH="$REPO/bin:$HOTSPOT_HOME/bin:/usr/bin:/bin" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus 2>&1) || rc=$?
assert_eq 1 "$rc" "discard failure exits nonzero"
assert_eq 1 "$(invocations "$RECORD_DISCARD")" "discard failure prevents a retry"
assert_contains "$out" "FAIL:could not discard chaos.jar" "discard failure is diagnosed"
[ ! -e "$MARKER_DISCARD" ] && pass || fail "discard failure reached agent patching"

# A failed cd must not launch a different wrapper from the caller's directory.
REPO=$(build_harness_fixture "$TEMP_DIR/record-cd" no "$TEMP_DIR/marker-cd")
mkdir "$TEMP_DIR/caller"
cat > "$TEMP_DIR/caller/gradlew" <<EOF
#!/usr/bin/env bash
: > "$TEMP_DIR/wrong-wrapper"
EOF
chmod +x "$TEMP_DIR/caller/gradlew"
rc=0
out=$(cd "$TEMP_DIR/caller" && env -i PATH="$HOTSPOT_HOME/bin:/usr/bin:/bin" FIXTURE_ROOT="$REPO" \
  bash -c '
    cd() {
      if [ "$1" = "$FIXTURE_ROOT" ]; then echo "fixture cd failed" >&2; return 1; fi
      builtin cd "$@"
    }
    export -f cd
    exec bash "$@"
  ' bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus 2>&1) || rc=$?
assert_eq 1 "$rc" "failed cd exits nonzero"
assert_contains "$out" "fixture cd failed" "the build attempted to enter the repository"
[ ! -e "$TEMP_DIR/wrong-wrapper" ] && pass || fail "failed cd ran the caller's Gradle wrapper"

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

# Signal-classified build failures (including the boundary) must not retry.
for status in 128 143; do
  RECORD_SIG="$TEMP_DIR/record-sig-$status"
  REPO=$(build_harness_fixture "$RECORD_SIG" no "$TEMP_DIR/marker-sig-$status")
  cat > "$REPO/gradlew" <<EOF
#!/usr/bin/env bash
: > "$REPO/ddprof-stresstest/build/libs/chaos.jar"
echo invoked >> "$RECORD_SIG"
exit $status
EOF
  chmod +x "$REPO/gradlew"
  rc=0
  env -i PATH="$HOTSPOT_HOME/bin:/usr/bin:/bin" \
    bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
  assert_eq "$status" "$rc" "a build status of $status propagates unchanged"
  assert_eq 1 "$(invocations "$RECORD_SIG")" "a build status of $status does not retry"
  [ ! -e "$REPO/ddprof-stresstest/build/libs/chaos.jar" ] \
    && pass || fail "a build status of $status left a jar behind"
  [ ! -e "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] \
    && pass || fail "a build status of $status left a readiness stamp behind"
done

# Deliver the signal only to the harness PID, not the build or its process group.
for signal in TERM KILL; do
  RECORD_INTERRUPT="$TEMP_DIR/record-interrupt-$signal"
  MARKER_INTERRUPT="$TEMP_DIR/marker-interrupt-$signal"
  REPO=$(build_harness_fixture "$RECORD_INTERRUPT" no "$MARKER_INTERRUPT")
  mv "$REPO/gradlew" "$REPO/gradlew-finish"
  cat > "$REPO/gradlew" <<'EOF'
#!/usr/bin/env bash
if [ -z "${INTERRUPT_BUILD:-}" ]; then exec ./gradlew-finish "$@"; fi
jar=ddprof-stresstest/build/libs/chaos.jar
trap 'sleep 0.1; printf shutdown >> "$jar"; touch build.received-term; exit 0' TERM
printf 'PK\003\004' > "$jar"
printf '%s\n' "$$" > build.pid.tmp
mv build.pid.tmp build.pid
while :; do sleep 0.05; done
EOF
  chmod +x "$REPO/gradlew"
  python3 - "$REPO" "$HOTSPOT_HOME" "$signal" "$RECORD_INTERRUPT" "$MARKER_INTERRUPT" <<'PY' \
    && pass || fail "harness PID $signal / build interruption recovery"
import os, pathlib, signal, subprocess, sys, time

repo, hotspot, mode, record, marker = sys.argv[1:]
root = pathlib.Path(repo)
jar = root / "ddprof-stresstest/build/libs/chaos.jar"
stamp = jar.with_suffix(".jar.ok")
pid_file = root / "build.pid"
env = {"PATH": f"{hotspot}/bin:/usr/bin:/bin"}
cmd = ["bash", str(root / "utils/run-chaos-harness.sh"), "10", "profiler", "bogus"]
with (root / "interrupt.log").open("w") as log:
    harness = subprocess.Popen(cmd, env={**env, "INTERRUPT_BUILD": "1"}, stdout=log, stderr=log)
    try:
        deadline = time.monotonic() + 5
        while not pid_file.exists() and harness.poll() is None and time.monotonic() < deadline:
            time.sleep(0.01)
        assert pid_file.exists() and jar.exists() and not stamp.exists(), "build did not leave a partial JAR"
        harness.send_signal(getattr(signal, f"SIG{mode}"))
        status = harness.wait(timeout=5)
        if mode == "TERM":
            assert status == 143, status
            assert (root / "build.received-term").exists(), "Gradle did not receive SIGTERM"
            assert not jar.exists() and not stamp.exists(), "cleanup happened before Gradle stopped"
            assert not pathlib.Path(marker).exists(), "cancellation did not stop the harness"
        else:
            assert status == -signal.SIGKILL and jar.exists(), status
    finally:
        if harness.poll() is None:
            harness.kill()
            harness.wait(timeout=5)
        if pid_file.exists() and not (root / "build.received-term").exists():
            try:
                os.kill(int(pid_file.read_text()), signal.SIGKILL)
            except ProcessLookupError:
                pass

if mode == "KILL":
    retry = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=5)
    assert retry.returncode == 1, retry.stderr
    assert pathlib.Path(record).exists(), "restart reused the truncated JAR instead of building"
    assert not pathlib.Path(record + ".stale").exists(), "restart did not discard the truncated JAR"
    assert jar.exists() and stamp.exists() and pathlib.Path(marker).exists(), retry.stderr
PY
done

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
MARKER_HS2="$TEMP_DIR/marker-hotspot-fail"
REPO=$(build_harness_fixture "$RECORD_HS2" yes "$MARKER_HS2")
rc=0
env -i PATH="$HOTSPOT_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21.0.3-tem \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the HotSpot retry hits the ALLOCATOR=bogus stop"
assert_eq "opts= args=:ddprof-stresstest:chaosJar -q --no-daemon -Dorg.gradle.jvmargs=-Xmx2048m" \
  "$(sed -n 2p "$RECORD_HS2" 2>/dev/null)" \
  "the retry follows a real failure on HotSpot too"
[ -f "$MARKER_HS2" ] && pass || fail "the HotSpot retry reaches agent patching"

# A valid prebuilt jar (artifact pipeline) skips Gradle, even without a stamp.
RECORD_PREBUILT="$TEMP_DIR/record-prebuilt"
REPO=$(build_harness_fixture "$RECORD_PREBUILT" no "$TEMP_DIR/marker-prebuilt")
cp "$VALID_CHAOS_JAR" "$REPO/ddprof-stresstest/build/libs/chaos.jar"
rc=0
env -i PATH="$ZING_FAKE_HOME/bin:/usr/bin:/bin" CHAOS_JDK=21-zing \
  CHAOS_JDK_DIR="$TEMP_DIR/chaos-jdk-dest" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires for the prebuilt jar"
assert_eq 0 "$(invocations "$RECORD_PREBUILT")" \
  "a prebuilt jar skips the inline build entirely"
[ -f "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok" ] && pass || fail "the prebuilt jar is stamped ready"

# A stamp without its JAR must be removed before a fresh build starts.
RECORD_STAMP="$TEMP_DIR/record-stale-stamp"
MARKER_STAMP="$TEMP_DIR/marker-stale-stamp"
REPO=$(build_harness_fixture "$RECORD_STAMP" no "$MARKER_STAMP")
: > "$REPO/ddprof-stresstest/build/libs/chaos.jar.ok"
rc=0
env -i PATH="$HOTSPOT_HOME/bin:/usr/bin:/bin" \
  bash "$REPO/utils/run-chaos-harness.sh" 10 profiler bogus >/dev/null 2>&1 || rc=$?
assert_eq 1 "$rc" "the ALLOCATOR=bogus stop fires after rebuilding with a stale stamp"
assert_eq 1 "$(invocations "$RECORD_STAMP")" "a stale stamp cannot skip a build"
[ ! -e "$RECORD_STAMP.stamp-stale" ] && pass || fail "Gradle saw an old stamp before writing the JAR"
[ -f "$MARKER_STAMP" ] && pass || fail "the fresh build reaches agent patching"

# A prebuilt jar in a read-only build output dir is still reused: readiness
# must not depend on writing a stamp next to it.
RECORD_RO="$TEMP_DIR/record-readonly"
MARKER_RO="$TEMP_DIR/marker-readonly"
REPO=$(build_harness_fixture "$RECORD_RO" no "$MARKER_RO")
cp "$VALID_CHAOS_JAR" "$REPO/ddprof-stresstest/build/libs/chaos.jar"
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
