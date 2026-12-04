#! /bin/bash

set -eo pipefail  # exit on any failure, including mid-pipeline
set -x

if [ ! -z "${CANCELLED:-}" ]; then
  exit 0
fi

if [ -z "$TARGET" ]; then
  echo "Expecting the TARGET variable to be set"
  exit 1
fi

HERE=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
REPO_ROOT=$( cd "${HERE}/../.." && pwd )

if [ -z "${JAVA_HOME}" ] || [ ! -x "${JAVA_HOME}/bin/java" ]; then
  # JAVA_HOME is unset or points to a non-existent binary; try the SDKMAN default.
  if [ -x ~/.sdkman/candidates/java/current/bin/java ]; then
    export JAVA_HOME=~/.sdkman/candidates/java/current
  else
    echo "ERROR: JAVA_HOME=${JAVA_HOME:-<unset>} does not point to a valid Java installation."
    exit 1
  fi
fi

echo "Using Java @ ${JAVA_HOME}"

source .gitlab/scripts/includes.sh

# Remove corrupt JARs from Gradle caches (non-ZIP content from failed/proxied downloads)
# JARs not starting with PK magic bytes are invalid and must be deleted before Gradle reads them
for cache_dir in .gradle ~/.gradle; do
  if [ -d "$cache_dir" ]; then
    find "$cache_dir" -name "*.jar" | while IFS= read -r jar; do
      magic=$(head -c 2 "$jar" 2>/dev/null | od -A n -t x1 | tr -d ' \n')
      if [ "$magic" != "504b" ]; then
        echo "WARN: removing corrupt JAR (magic=${magic:-empty}): $jar"
        rm -f "$jar"
      fi
    done
  fi
done

function onexit {
  mkdir -p "${REPO_ROOT}/test/${TARGET}/reports"
  mkdir -p "${REPO_ROOT}/test/${TARGET}/logs"
  mv "${REPO_ROOT}/ddprof-test/build/reports" "${REPO_ROOT}/test/${TARGET}/" 2>/dev/null || true
  mv /tmp/*.jfr "${REPO_ROOT}/test/${TARGET}/logs" 2>/dev/null || true
  mv /tmp/*.json "${REPO_ROOT}/test/${TARGET}/logs" 2>/dev/null || true
  mv /tmp/*.txt "${REPO_ROOT}/test/${TARGET}/logs" 2>/dev/null || true
  find . -name 'hs_err*' | xargs -I {} cp {} "${REPO_ROOT}/test/${TARGET}/logs" 2>/dev/null || true
}

trap onexit EXIT

set -x
./gradlew -Pddprof_version="$(get_version)" -Pskip-cpp-tests -PproductionBuild :ddprof-lib:assembleReleaseJar --no-build-cache --stacktrace --info --no-watch-fs --no-daemon

mkdir -p "${REPO_ROOT}/libs"
cp -r "${REPO_ROOT}/ddprof-lib/build/native/release/META-INF/native-libs/"* "${REPO_ROOT}/libs/"

# Self-check: fail this job, not only the later deploy job, unless every library
# it ships carries DDPROF_BUILD_KIND=production. Same check as deploy's packaging gate.
./gradlew -Pddprof_version="$(get_version)" -Pskip-native -Pwith-libs="${REPO_ROOT}/libs" :ddprof-lib:verifyExternalLibsBuildKind --no-build-cache --stacktrace --no-watch-fs --no-daemon

# Assert what the artifact requires from the host that will load it. musl
# targets carry no glibc symbol versions, so the check does not apply to them.
case "${TARGET}" in
  *-musl)
    echo "Skipping ABI floor check for ${TARGET} (musl)"
    ;;
  *)
    source "${REPO_ROOT}/.gitlab/config.env"
    "${HERE}/check-abi-floor.sh" \
      "${REPO_ROOT}/libs/${TARGET}/libjavaProfiler.so" \
      "${SHIPPED_GLIBC_FLOOR}"
    ;;
esac
