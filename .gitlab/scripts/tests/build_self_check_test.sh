#! /bin/bash
# Copyright 2026, Datadog, Inc.
# Hermetic tests for build.sh's build-kind self-check: bash .gitlab/scripts/tests/build_self_check_test.sh
# build.sh runs in a scratch repo with stubs for ./gradlew, includes.sh, config.env and
# check-abi-floor.sh; a stub `mv` keeps its exit trap from moving the host's /tmp files.

# The run_* helpers are invoked indirectly, as arguments to the assert_*
# helpers, which shellcheck cannot see.
# shellcheck disable=SC2329

set -eo pipefail

HERE=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
# Overridable so the self-check can be mutation-checked against this suite.
BUILD_SH="${BUILD_SH:-${HERE}/../build.sh}"

FAILED=0
WORK=$(mktemp -d)
trap 'rm -rf "${WORK}"' EXIT

ROOT="${WORK}/repo"
mkdir -p "${ROOT}/.gitlab/scripts" "${WORK}/bin" "${WORK}/home" "${WORK}/jdk/bin"
cp "${BUILD_SH}" "${ROOT}/.gitlab/scripts/build.sh"
printf '#! /bin/bash\nexit 0\n' > "${WORK}/jdk/bin/java"
chmod +x "${WORK}/jdk/bin/java"
echo 'function get_version() { echo 1.0.0-TEST; }' > "${ROOT}/.gitlab/scripts/includes.sh"
echo 'SHIPPED_GLIBC_FLOOR=2.17' > "${ROOT}/.gitlab/config.env"

# Records that the ABI floor check, which runs after the self-check, was reached.
cat > "${ROOT}/.gitlab/scripts/check-abi-floor.sh" <<'STUB'
#! /bin/bash
echo "abi-floor $*" >> "${FAKE_LOG}"
STUB
chmod +x "${ROOT}/.gitlab/scripts/check-abi-floor.sh"

# A stub gradlew: the assemble call writes the release library; the self-check
# fails with FAKE_VERIFY_STATUS, or with 3 if build.sh has not copied the
# library into the -Pwith-libs directory yet.
cat > "${ROOT}/gradlew" <<'STUB'
#! /bin/bash
echo "gradlew $*" >> "${FAKE_LOG}"
case " $* " in
  *" :ddprof-lib:assembleReleaseJar "*)
    out=ddprof-lib/build/native/release/META-INF/native-libs/linux-x64
    mkdir -p "${out}" && echo lib > "${out}/libjavaProfiler.so"
    ;;
  *" :ddprof-lib:verifyExternalLibsBuildKind "*)
    for a in "$@"; do
      case "$a" in -Pwith-libs=*) libs="${a#-Pwith-libs=}" ;; esac
    done
    [ -f "${libs:-/nonexistent}/linux-x64/libjavaProfiler.so" ] || exit 3
    exit "${FAKE_VERIFY_STATUS:-0}"
    ;;
esac
STUB
chmod +x "${ROOT}/gradlew"

printf '#! /bin/bash\nexit 0\n' > "${WORK}/bin/mv"
chmod +x "${WORK}/bin/mv"

run_build() {
  rm -rf "${ROOT}/libs" "${ROOT}/ddprof-lib"
  : > "${WORK}/log"
  (cd "${ROOT}" && env -u CANCELLED HOME="${WORK}/home" JAVA_HOME="${WORK}/jdk" \
      PATH="${WORK}/bin:${PATH}" FAKE_LOG="${WORK}/log" TARGET=linux-x64 "$@" \
      bash .gitlab/scripts/build.sh) > "${WORK}/out" 2>&1
}

run_build_verify_fails() {
  run_build FAKE_VERIFY_STATUS=1
}

assert_pass() {
  local desc="$1"; shift
  if "$@"; then
    echo "PASS: ${desc}"
  else
    echo "FAIL: ${desc} — expected build.sh to succeed"
    sed 's/^/      /' "${WORK}/out"
    FAILED=1
  fi
}

assert_fail() {
  local desc="$1"; shift
  if "$@"; then
    echo "FAIL: ${desc} — expected build.sh to fail"
    FAILED=1
  else
    echo "PASS: ${desc}"
  fi
}

assert_log_matches() {
  local desc="$1" pattern="$2"
  if grep -qE -- "${pattern}" "${WORK}/log"; then
    echo "PASS: ${desc}"
  else
    echo "FAIL: ${desc} — no call matches '${pattern}'"
    sed 's/^/      /' "${WORK}/log"
    FAILED=1
  fi
}

# Passes if one logged ./gradlew call contains every argument as a fixed string.
assert_gradle_call() {
  local desc="$1" line text
  shift
  while IFS= read -r line; do
    [[ "${line}" == "gradlew "* ]] || continue
    for text in "$@"; do
      [[ "${line}" == *"${text}"* ]] || continue 2
    done
    echo "PASS: ${desc}"
    return
  done < "${WORK}/log"
  echo "FAIL: ${desc} — no gradlew call contains all of: $*"
  sed 's/^/      /' "${WORK}/log"
  FAILED=1
}

assert_log_lacks() {
  local desc="$1" pattern="$2"
  if grep -qE -- "${pattern}" "${WORK}/log"; then
    echo "FAIL: ${desc} — a call matches '${pattern}'"
    sed 's/^/      /' "${WORK}/log"
    FAILED=1
  else
    echo "PASS: ${desc}"
  fi
}

assert_pass "a production library passes the self-check" run_build
assert_gradle_call "the release library is compiled with -PproductionBuild" \
  " -PproductionBuild " " :ddprof-lib:assembleReleaseJar "
assert_gradle_call "the self-check scans the copied libs directory without compiling" \
  " -Pskip-native " " -Pwith-libs=${ROOT}/libs " " :ddprof-lib:verifyExternalLibsBuildKind "
assert_log_matches "the ABI floor check runs after a passing self-check" '^abi-floor '

assert_fail "a failing self-check fails build.sh" run_build_verify_fails
assert_log_matches "the self-check ran" ':ddprof-lib:verifyExternalLibsBuildKind '
assert_log_lacks "nothing runs after a failing self-check" '^abi-floor '

exit "${FAILED}"
