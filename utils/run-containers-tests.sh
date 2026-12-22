#!/bin/bash
# Copyright 2026, Datadog, Inc
#
# Run tests in containers with various OS/libc/JDK combinations (similar to CI)
# Defaults to Podman; use --container=docker to use Docker.
# Uses two-level container image caching:
#   1. Base image with OS + build tools (java-profiler-base:<libc>-<arch>)
#   2. JDK-specific image on top (java-profiler-test:<libc>-jdk<version>-<arch>)
#
# Usage: ./utils/run-containers-tests.sh [options]
#   --libc=glibc|musl|all[,..]    (default: glibc)
#   --jdk=8|11|17|21|25|8-j9|11-j9|17-j9|21-j9|17-graal|21-graal|25-graal|17-zing|21-zing|regular|j9|graal|zing|all[,..]
#                                   (default: 21)
#   --arch=x64|aarch64|all[,..]   (default: auto-detect)
#   --config=debug|release|asan|tsan|all[,..]   (default: debug)
#   --container=podman|docker  (default: podman)
#   --tests="TestPattern"    (optional, specific test to run)
#   --test-max-heap=SIZE     (optional, test JVM heap as -PtestMaxHeap, e.g. 2g; default 512m)
#   --gtest                  (enable C++ gtests, disabled by default)
#   --gtest-task=Task        (run one C++ gtest task; full task paths are single-cell only)
#   --shell                  (drop to shell instead of running tests; enables SYS_PTRACE for gdb)
#   --mount                  (mount local repo instead of cloning - faster but may have stale artifacts)
#   --rebuild                (force rebuild of container images)
#   --rebuild-base           (force rebuild of the base image, and of the JDK image built on it)
#   --coverage-out=DIR       (single cell: run :ddprof-lib:coverageReport -PenableCoverage and
#                             export reports, raw JaCoCo data and classes to DIR)
#   --matrix                 (preview a full matrix; unset dimensions expand to all)
#   --run                    (execute an inferred matrix without prompting)
#   --fail-fast              (stop matrix execution on first failure)
#   --help                   (show this help)

set -e

# Defaults
ORIGINAL_ARGS=("$@")
CONTAINER_RUNTIME="${CONTAINER_RUNTIME:-podman}"
LIBC="glibc"
JDK_VERSION="21"
ARCH=""
CONFIG="debug"
TESTS=""
TEST_MAX_HEAP=""
TEST_MAX_HEAP_SET=false
GTEST_TASK=""
COVERAGE_OUT=""
COVERAGE_OUT_SET=false
SHELL_MODE=false
MOUNT_MODE=false
GTEST_ENABLED=false
REBUILD=false
REBUILD_BASE=false
MATRIX_MODE=false
RUN_MATRIX=false
FAIL_FAST=false
LIBC_SET=false
JDK_SET=false
ARCH_SET=false
CONFIG_SET=false
PASS_THROUGH_ARGS=()
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BASE_IMAGE_PREFIX="java-profiler-base"
IMAGE_PREFIX="java-profiler-test"

selinux_enforcing() {
    if [[ -r /sys/fs/selinux/enforce ]]; then
        [[ "$(cat /sys/fs/selinux/enforce)" == "1" ]]
    elif command -v getenforce >/dev/null 2>&1; then
        [[ "$(getenforce)" == "Enforcing" ]]
    else
        false
    fi
}

# git for the host-side clone, isolated from a caller's repository and user settings.
# The container's git (2.34 in the glibc image) cannot read reftable repositories.
host_clone_git() {
    env -u GIT_DIR -u GIT_WORK_TREE -u GIT_DEFAULT_REF_FORMAT \
        git -c init.defaultRefFormat=files -c core.hooksPath=/dev/null "$@"
}

# Shallow-clone the committed HEAD of PROJECT_ROOT into SOURCE_CLONE_DIR, a self-contained
# repo the container clones from. A worktree's .git file points at the main repository,
# which is not mounted in the container.
clone_source_for_container() {
    local commit
    mkdir -p "$PROJECT_ROOT/build"
    SOURCE_CLONE_DIR=$(mktemp -d "$PROJECT_ROOT/build/container-source.XXXXXX")
    # mktemp creates 0700 and the umask may be 077, but a container user that is not
    # the host owner must still read the clone.
    chmod 755 "$SOURCE_CLONE_DIR"
    # A literal path with --no-local: git would URL-decode a file:// URL (a %20 in the
    # path becomes a space), and plain local clones ignore --depth.
    if ! (umask 022 && host_clone_git clone --quiet --no-checkout --no-local --depth 1 "$PROJECT_ROOT" "$SOURCE_CLONE_DIR"); then
        echo "Error: could not clone $PROJECT_ROOT for the container (see git's error above). Clone mode needs a git checkout; use --mount otherwise."
        exit 1
    fi
    if ! commit=$(host_clone_git -C "$SOURCE_CLONE_DIR" rev-parse --verify --quiet HEAD); then
        echo "Error: $PROJECT_ROOT has no commit to clone. Commit first, or use --mount."
        exit 1
    fi
    echo ">>> Source commit: $commit"
}

# Fail early when the runtime cannot show host_dir inside the container: a macOS VM
# (podman machine, colima) that does not share the path either fails the mount or
# mounts its own directory of the same name.
probe_source_mount() {
    local host_dir=$1 marker=$2 volume_options=$3 output status=0
    output=$("$CONTAINER_RUNTIME" run --rm $CONTAINER_PLATFORM -v "$host_dir:/probe$volume_options" \
        "$IMAGE_NAME" test -e "/probe/$marker" 2>&1) || status=$?
    if [[ $status -eq 0 ]]; then
        return 0
    fi
    if [[ -n "$output" ]]; then
        echo "$output"
    fi
    # test exits 1 when the marker is missing; other codes come from the runtime itself.
    if [[ $status -eq 1 ]]; then
        echo "Error: $host_dir is not visible or not readable inside the container ($marker not found)."
    else
        echo "Error: $CONTAINER_RUNTIME could not start the probe container for $host_dir (exit $status)."
    fi
    echo "On macOS, podman machine and colima share only some host directories with their VM; a checkout outside them must move under a shared directory or get a VM mount."
    if [[ "${CONTAINER_RUNTIME##*/}" != "podman" ]] && selinux_enforcing; then
        echo "On this SELinux-enforcing host, the script relabels mounts only for podman; use --container=podman."
    fi
    exit 1
}

# Auto-detect architecture
detect_arch() {
    local machine
    machine=$(uname -m)
    case "$machine" in
        x86_64|amd64)
            echo "x64"
            ;;
        aarch64|arm64)
            echo "aarch64"
            ;;
        *)
            echo "x64"  # default fallback
            ;;
    esac
}

# JDK Download URLs (Bellsoft Liberica for musl)
get_musl_jdk_url() {
    local version=$1
    local arch=$2

    case "$version-$arch" in
        8-x64)      echo "https://download.bell-sw.com/java/8u462+11/bellsoft-jdk8u462+11-linux-x64-musl-lite.tar.gz" ;;
        8-aarch64)  echo "https://download.bell-sw.com/java/8u462+11/bellsoft-jdk8u462+11-linux-aarch64-musl-lite.tar.gz" ;;
        11-x64)     echo "https://download.bell-sw.com/java/11.0.28+12/bellsoft-jdk11.0.28+12-linux-x64-musl-lite.tar.gz" ;;
        11-aarch64) echo "https://download.bell-sw.com/java/11.0.28+12/bellsoft-jdk11.0.28+12-linux-aarch64-musl-lite.tar.gz" ;;
        17-x64)     echo "https://download.bell-sw.com/java/17.0.16+12/bellsoft-jdk17.0.16+12-linux-x64-musl-lite.tar.gz" ;;
        17-aarch64) echo "https://download.bell-sw.com/java/17.0.16+12/bellsoft-jdk17.0.16+12-linux-aarch64-musl-lite.tar.gz" ;;
        21-x64)     echo "https://download.bell-sw.com/java/21.0.8+12/bellsoft-jdk21.0.8+12-linux-x64-musl-lite.tar.gz" ;;
        21-aarch64) echo "https://download.bell-sw.com/java/21.0.8+12/bellsoft-jdk21.0.8+12-linux-aarch64-musl-lite.tar.gz" ;;
        25-x64)     echo "https://download.bell-sw.com/java/25.0.2+12/bellsoft-jdk25.0.2+12-linux-x64-musl-lite.tar.gz" ;;
        25-aarch64) echo "https://download.bell-sw.com/java/25.0.2+12/bellsoft-jdk25.0.2+12-linux-aarch64-musl-lite.tar.gz" ;;
        *)          echo "" ;;
    esac
}

# JDK Download URLs (Eclipse Temurin for glibc)
get_glibc_jdk_url() {
    local version=$1
    local arch=$2

    case "$version-$arch" in
        8-x64)      echo "https://github.com/adoptium/temurin8-binaries/releases/download/jdk8u462-b08/OpenJDK8U-jdk_x64_linux_hotspot_8u462b08.tar.gz" ;;
        8-aarch64)  echo "https://github.com/adoptium/temurin8-binaries/releases/download/jdk8u462-b08/OpenJDK8U-jdk_aarch64_linux_hotspot_8u462b08.tar.gz" ;;
        11-x64)     echo "https://github.com/adoptium/temurin11-binaries/releases/download/jdk-11.0.28%2B6/OpenJDK11U-jdk_x64_linux_hotspot_11.0.28_6.tar.gz" ;;
        11-aarch64) echo "https://github.com/adoptium/temurin11-binaries/releases/download/jdk-11.0.28%2B6/OpenJDK11U-jdk_aarch64_linux_hotspot_11.0.28_6.tar.gz" ;;
        17-x64)     echo "https://github.com/adoptium/temurin17-binaries/releases/download/jdk-17.0.16%2B8/OpenJDK17U-jdk_x64_linux_hotspot_17.0.16_8.tar.gz" ;;
        17-aarch64) echo "https://github.com/adoptium/temurin17-binaries/releases/download/jdk-17.0.16%2B8/OpenJDK17U-jdk_aarch64_linux_hotspot_17.0.16_8.tar.gz" ;;
        21-x64)     echo "https://github.com/adoptium/temurin21-binaries/releases/download/jdk-21.0.8%2B9/OpenJDK21U-jdk_x64_linux_hotspot_21.0.8_9.tar.gz" ;;
        21-aarch64) echo "https://github.com/adoptium/temurin21-binaries/releases/download/jdk-21.0.8%2B9/OpenJDK21U-jdk_aarch64_linux_hotspot_21.0.8_9.tar.gz" ;;
        25-x64)     echo "https://github.com/adoptium/temurin25-binaries/releases/download/jdk-25.0.2%2B10/OpenJDK25U-jdk_x64_linux_hotspot_25.0.2_10.tar.gz" ;;
        25-aarch64) echo "https://github.com/adoptium/temurin25-binaries/releases/download/jdk-25.0.2%2B10/OpenJDK25U-jdk_aarch64_linux_hotspot_25.0.2_10.tar.gz" ;;
        *)          echo "" ;;
    esac
}

# JDK Download URLs (Oracle GraalVM)
# Versions match the SDKMAN-installed builds used in CI (java_setup.sh +
# cache_java.yml: JAVA_<v>_GRAAL_VERSION).  Using Oracle's stable archive
# URLs (not "latest") so the docker images match the CI configuration.
get_graal_jdk_url() {
    local version=$1
    local arch=$2
    # Oracle GraalVM archive arch labels: x64 / aarch64 (same as our $arch)
    case "$version-$arch" in
        17-x64)     echo "https://download.oracle.com/graalvm/17/archive/graalvm-jdk-17.0.12_linux-x64_bin.tar.gz" ;;
        17-aarch64) echo "https://download.oracle.com/graalvm/17/archive/graalvm-jdk-17.0.12_linux-aarch64_bin.tar.gz" ;;
        21-x64)     echo "https://download.oracle.com/graalvm/21/archive/graalvm-jdk-21.0.4_linux-x64_bin.tar.gz" ;;
        21-aarch64) echo "https://download.oracle.com/graalvm/21/archive/graalvm-jdk-21.0.4_linux-aarch64_bin.tar.gz" ;;
        25-x64)     echo "https://download.oracle.com/graalvm/25/archive/graalvm-jdk-25_linux-x64_bin.tar.gz" ;;
        25-aarch64) echo "https://download.oracle.com/graalvm/25/archive/graalvm-jdk-25_linux-aarch64_bin.tar.gz" ;;
        *)          echo "" ;;
    esac
}

# JDK Download URLs (IBM Semeru OpenJ9)
get_j9_jdk_url() {
    local version=$1
    local arch=$2

    case "$version-$arch" in
        8-x64)      echo "https://github.com/ibmruntimes/semeru8-binaries/releases/download/jdk8u482-b08_openj9-0.57.0/ibm-semeru-open-jdk_x64_linux_8u482b08_openj9-0.57.0.tar.gz" ;;
        8-aarch64)  echo "https://github.com/ibmruntimes/semeru8-binaries/releases/download/jdk8u482-b08_openj9-0.57.0/ibm-semeru-open-jdk_aarch64_linux_8u482b08_openj9-0.57.0.tar.gz" ;;
        11-x64)     echo "https://github.com/ibmruntimes/semeru11-binaries/releases/download/jdk-11.0.30%2B7_openj9-0.57.0/ibm-semeru-open-jdk_x64_linux_11.0.30_7_openj9-0.57.0.tar.gz" ;;
        11-aarch64) echo "https://github.com/ibmruntimes/semeru11-binaries/releases/download/jdk-11.0.30%2B7_openj9-0.57.0/ibm-semeru-open-jdk_aarch64_linux_11.0.30_7_openj9-0.57.0.tar.gz" ;;
        17-x64)     echo "https://github.com/ibmruntimes/semeru17-binaries/releases/download/jdk-17.0.18%2B8_openj9-0.57.0/ibm-semeru-open-jdk_x64_linux_17.0.18_8_openj9-0.57.0.tar.gz" ;;
        17-aarch64) echo "https://github.com/ibmruntimes/semeru17-binaries/releases/download/jdk-17.0.18%2B8_openj9-0.57.0/ibm-semeru-open-jdk_aarch64_linux_17.0.18_8_openj9-0.57.0.tar.gz" ;;
        21-x64)     echo "https://github.com/ibmruntimes/semeru21-binaries/releases/download/jdk-21.0.10%2B7_openj9-0.57.0/ibm-semeru-open-jdk_x64_linux_21.0.9_10_openj9-0.56.0.tar.gz" ;;
        21-aarch64) echo "https://github.com/ibmruntimes/semeru21-binaries/releases/download/jdk-21.0.10%2B7_openj9-0.57.0/ibm-semeru-open-jdk_aarch64_linux_21.0.9_10_openj9-0.56.0.tar.gz" ;;
        *)          echo "" ;;
    esac
}

# JDK Download URLs and digests (Azul Prime / Zing, single source of truth in install-zing.sh)
get_zing_jdk_url() {
    local version=$1
    local arch=$2
    "$SCRIPT_DIR/install-zing.sh" --print-url --version="$version" --arch="$arch" 2>/dev/null || echo ""
}

get_zing_jdk_sha256() {
    local version=$1
    local arch=$2
    "$SCRIPT_DIR/install-zing.sh" --print-sha256 --version="$version" --arch="$arch" 2>/dev/null || echo ""
}

join_by() {
    local delimiter=$1
    shift
    local first=true
    local item
    for item in "$@"; do
        if $first; then
            printf "%s" "$item"
            first=false
        else
            printf "%s%s" "$delimiter" "$item"
        fi
    done
}

json_escape() {
    local value=$1
    value=${value//\\/\\\\}
    value=${value//\"/\\\"}
    value=${value//$'\n'/\\n}
    value=${value//$'\r'/\\r}
    value=${value//$'\t'/\\t}
    printf "%s" "$value"
}

original_command() {
    if [[ ${#ORIGINAL_ARGS[@]} -eq 0 ]]; then
        echo "./utils/run-containers-tests.sh"
    else
        echo "./utils/run-containers-tests.sh $(join_by " " "${ORIGINAL_ARGS[@]}")"
    fi
}

contains_value() {
    local needle=$1
    shift
    local value
    for value in "$@"; do
        if [[ "$value" == "$needle" ]]; then
            return 0
        fi
    done
    return 1
}

validate_dimension_value() {
    local name=$1
    local value=$2

    case "$value" in
        ""|,*|*,|*,,*)
            echo "Error: --$name contains an empty value" >&2
            exit 1
            ;;
    esac
}

# Bash 3.2 lacks namerefs, so these helpers use eval with array names supplied only by internal callers; values remain quoted.
append_unique_line() {
    local array_name=$1
    local value=$2

    eval "contains_value \"\$value\" \"\${${array_name}[@]}\"" && return
    eval "$array_name+=(\"\$value\")"
}

read_string_into_array() {
    local array_name=$1
    local values=$2
    local line
    eval "$array_name=()"
    while IFS= read -r line; do
        eval "$array_name+=(\"\$line\")"
    done <<< "$values"
}

expand_dimension() {
    local value=$1
    local name=$2
    shift 2
    local all_values=("$@")
    local expanded=()
    local token
    local tokens=()

    validate_dimension_value "$name" "$value"
    IFS=',' read -ra tokens <<< "$value"
    for token in "${tokens[@]}"; do
        if [[ -z "$token" ]]; then
            echo "Error: --$name contains an empty value" >&2
            exit 1
        elif [[ "$token" == "all" ]]; then
            local all_value
            for all_value in "${all_values[@]}"; do
                append_unique_line expanded "$all_value"
            done
        elif contains_value "$token" "${all_values[@]}"; then
            append_unique_line expanded "$token"
        else
            echo "Error: --$name must be one or more of: $(join_by "|" "${all_values[@]}")|all" >&2
            exit 1
        fi
    done

    printf "%s\n" "${expanded[@]}"
}

expand_jdk_dimension() {
    local value=$1
    local regular_jdks=(8 11 17 21 25)
    local j9_jdks=(8-j9 11-j9 17-j9 21-j9)
    local graal_jdks=(17-graal 21-graal 25-graal)
    local zing_jdks=(17-zing 21-zing)
    local all_jdks=("${regular_jdks[@]}" "${j9_jdks[@]}" "${graal_jdks[@]}" "${zing_jdks[@]}")
    local expanded=()
    local token
    local tokens=()

    validate_dimension_value "jdk" "$value"
    IFS=',' read -ra tokens <<< "$value"
    for token in "${tokens[@]}"; do
        case "$token" in
            "")
                echo "Error: --jdk contains an empty value" >&2
                exit 1
                ;;
            all)
                local all_jdk
                for all_jdk in "${all_jdks[@]}"; do
                    append_unique_line expanded "$all_jdk"
                done
                ;;
            regular)
                local regular_jdk
                for regular_jdk in "${regular_jdks[@]}"; do
                    append_unique_line expanded "$regular_jdk"
                done
                ;;
            j9)
                local j9_jdk
                for j9_jdk in "${j9_jdks[@]}"; do
                    append_unique_line expanded "$j9_jdk"
                done
                ;;
            graal)
                local graal_jdk
                for graal_jdk in "${graal_jdks[@]}"; do
                    append_unique_line expanded "$graal_jdk"
                done
                ;;
            zing)
                local zing_jdk
                for zing_jdk in "${zing_jdks[@]}"; do
                    append_unique_line expanded "$zing_jdk"
                done
                ;;
            *)
                if contains_value "$token" "${all_jdks[@]}"; then
                    append_unique_line expanded "$token"
                else
                    echo "Error: --jdk must be one or more of: 8|11|17|21|25|8-j9|11-j9|17-j9|21-j9|17-graal|21-graal|25-graal|17-zing|21-zing|regular|j9|graal|zing|all" >&2
                    exit 1
                fi
                ;;
        esac
    done

    printf "%s\n" "${expanded[@]}"
}

skip_reason() {
    local libc=$1
    local jdk=$2
    local config=$3
    local arch=$4

    if [[ "$libc" == "musl" && "$jdk" == *-j9 ]]; then
        echo "J9/OpenJ9 is not available for musl libc"
    elif [[ "$libc" == "musl" && "$jdk" == *-graal ]]; then
        echo "GraalVM is not available for musl libc"
    elif [[ "$libc" == "musl" && "$jdk" == *-zing ]]; then
        echo "Zing is not available for musl libc"
    elif [[ "$jdk" == *-graal && "$config" == "asan" ]]; then
        echo "GraalVM is not compatible with ASan shadow memory ranges"
    elif [[ "$jdk" == *-zing && ( "$config" == "asan" || "$config" == "tsan" ) ]]; then
        echo "Zing is not compatible with sanitizer shadow memory ranges"
    elif [[ "$libc" == "glibc" && "$arch" == "aarch64" && ( "$jdk" == "8" || "$jdk" == "11" ) ]]; then
        echo "HotSpot 8/11 are skipped on glibc aarch64 in CI"
    elif [[ "$libc" == "musl" && ( "$config" == "asan" || "$config" == "tsan" ) ]]; then
        echo "sanitizer configs are filtered out for musl in CI"
    fi
}

cell_status_symbol() {
    local status=$1
    local style=${2:-text}

    case "$status" in
        pending)
            printf "TODO"
            ;;
        passed)
            if [[ "$style" == "emoji" ]]; then
                printf "✅"
            else
                printf "PASS"
            fi
            ;;
        failed)
            if [[ "$style" == "emoji" ]]; then
                printf "❌"
            else
                printf "FAIL"
            fi
            ;;
        skipped)
            printf "-"
            ;;
        cancelled)
            if [[ "$style" == "emoji" ]]; then
                printf "🚫"
            else
                printf "CANCEL"
            fi
            ;;
        *)
            printf "%s" "$status"
            ;;
    esac
}

matrix_column_name() {
    local libc=$1
    local arch=$2
    local config=$3
    local arch_label=$arch

    if [[ "$arch_label" == "x64" ]]; then
        arch_label="amd64"
    fi

    printf "%s-%s/%s" "$libc" "$arch_label" "$config"
}

repeat_char() {
    local char=$1
    local count=$2
    local i

    for ((i = 0; i < count; i++)); do
        printf "%s" "$char"
    done
}

display_width() {
    local value=$1

    case "$value" in
        "✅"|"❌"|"🚫")
            printf "2"
            ;;
        *)
            printf "%d" "${#value}"
            ;;
    esac
}

print_padded() {
    local value=$1
    local width=$2
    local visible_width
    local padding

    visible_width=$(display_width "$value")
    padding=$((width - visible_width))
    printf "%s" "$value"
    if (( padding > 0 )); then
        repeat_char " " "$padding"
    fi
}

print_table_separator() {
    local jdk_width=$1
    local status_width=$2
    local columns=$3
    local i

    printf "+"
    repeat_char "-" "$((jdk_width + 2))"
    printf "+"
    for ((i = 0; i < columns; i++)); do
        repeat_char "-" "$((status_width + 2))"
        printf "+"
    done
    printf "\n"
}

print_matrix_status_table() {
    local style=${1:-text}
    local i j row col cell_value
    local columns=()
    local rows=()
    local jdk_width=3
    local status_width=4

    for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
        append_unique_line columns "$(matrix_column_name "${MATRIX_CELL_LIBCS[$i]}" "${MATRIX_CELL_ARCHES[$i]}" "${MATRIX_CELL_CONFIGS[$i]}")"
        append_unique_line rows "${MATRIX_CELL_JDKS[$i]}"
    done

    for row in "${rows[@]}"; do
        if (( ${#row} > jdk_width )); then
            jdk_width=${#row}
        fi
    done
    for col in "${columns[@]}"; do
        if (( ${#col} > status_width )); then
            status_width=${#col}
        fi
    done

    echo "Status overview"
    echo
    print_table_separator "$jdk_width" "$status_width" "${#columns[@]}"
    printf "| "
    print_padded "JDK" "$jdk_width"
    printf " |"
    for col in "${columns[@]}"; do
        printf " "
        print_padded "$col" "$status_width"
        printf " |"
    done
    printf "\n"
    print_table_separator "$jdk_width" "$status_width" "${#columns[@]}"

    for row in "${rows[@]}"; do
        printf "| "
        print_padded "$row" "$jdk_width"
        printf " |"
        for ((j = 0; j < ${#columns[@]}; j++)); do
            col="${columns[$j]}"
            cell_value=""
            for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
                if [[ "${MATRIX_CELL_JDKS[$i]}" == "$row" ]] && [[ "$(matrix_column_name "${MATRIX_CELL_LIBCS[$i]}" "${MATRIX_CELL_ARCHES[$i]}" "${MATRIX_CELL_CONFIGS[$i]}")" == "$col" ]]; then
                    cell_value=$(cell_status_symbol "${MATRIX_CELL_STATUSES[$i]}" "$style")
                    break
                fi
            done
            printf " "
            print_padded "${cell_value:--}" "$status_width"
            printf " |"
        done
        printf "\n"
    done
    print_table_separator "$jdk_width" "$status_width" "${#columns[@]}"
}

print_matrix_legend() {
    echo "Legend: ✅ passed | ❌ failed | - skipped | 🚫 cancelled"
}

print_failed_cells() {
    local i has_failures=false

    for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
        if [[ "${MATRIX_CELL_STATUSES[$i]}" == "failed" ]]; then
            if ! $has_failures; then
                echo
                echo "Failed cells:"
                has_failures=true
            fi
            echo "- jdk=${MATRIX_CELL_JDKS[$i]}, libc=${MATRIX_CELL_LIBCS[$i]}, arch=${MATRIX_CELL_ARCHES[$i]}, config=${MATRIX_CELL_CONFIGS[$i]}, exit_code=${MATRIX_CELL_EXIT_CODES[$i]}"
        fi
    done
}

print_skipped_cells() {
    local i has_skips=false

    for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
        if [[ "${MATRIX_CELL_STATUSES[$i]}" == "skipped" ]]; then
            if ! $has_skips; then
                echo
                echo "Skipped cells:"
                has_skips=true
            fi
            echo "- jdk=${MATRIX_CELL_JDKS[$i]}, libc=${MATRIX_CELL_LIBCS[$i]}, arch=${MATRIX_CELL_ARCHES[$i]}, config=${MATRIX_CELL_CONFIGS[$i]}: ${MATRIX_CELL_REASONS[$i]}"
        fi
    done
}

prepare_matrix_cells() {
    local libc arch jdk config reason

    MATRIX_TOTAL=0
    MATRIX_RUNNABLE=0
    MATRIX_SKIPPED=0
    MATRIX_CELL_LIBCS=()
    MATRIX_CELL_ARCHES=()
    MATRIX_CELL_JDKS=()
    MATRIX_CELL_CONFIGS=()
    MATRIX_CELL_STATUSES=()
    MATRIX_CELL_EXIT_CODES=()
    MATRIX_CELL_REASONS=()

    for libc in "${MATRIX_LIBCS[@]}"; do
        for arch in "${MATRIX_ARCHES[@]}"; do
            for jdk in "${MATRIX_JDKS[@]}"; do
                for config in "${MATRIX_CONFIGS[@]}"; do
                    ((MATRIX_TOTAL += 1))
                    reason=$(skip_reason "$libc" "$jdk" "$config" "$arch")
                    if [[ -n "$reason" ]]; then
                        ((MATRIX_SKIPPED += 1))
                        MATRIX_CELL_STATUSES+=("skipped")
                        MATRIX_CELL_EXIT_CODES+=("null")
                        MATRIX_CELL_REASONS+=("$reason")
                    else
                        ((MATRIX_RUNNABLE += 1))
                        MATRIX_CELL_STATUSES+=("pending")
                        MATRIX_CELL_EXIT_CODES+=("null")
                        MATRIX_CELL_REASONS+=("")
                    fi
                    MATRIX_CELL_LIBCS+=("$libc")
                    MATRIX_CELL_ARCHES+=("$arch")
                    MATRIX_CELL_JDKS+=("$jdk")
                    MATRIX_CELL_CONFIGS+=("$config")
                done
            done
        done
    done
}

print_matrix_preview() {
    echo "=== Container Test Matrix ==="
    echo "LIBC filter:   $LIBC"
    echo "Arch filter:   $ARCH"
    echo "JDK filter:    $JDK_VERSION"
    echo "Config filter: $CONFIG"
    echo "Runtime:       $CONTAINER_RUNTIME"
    echo "Mode:          $(if $RUN_MATRIX; then echo 'run'; else echo 'preview'; fi)"
    echo "============================="
    echo "Generated cells: $MATRIX_TOTAL"
    echo "Runnable cells:  $MATRIX_RUNNABLE"
    echo "Skipped cells:   $MATRIX_SKIPPED"
    echo
    print_matrix_status_table emoji
    print_skipped_cells
}

write_matrix_reports() {
    local start_time=$1
    local end_time=$2
    local passed=$3
    local failed=$4
    local skipped=$5
    local cancelled=$6
    local report_dir="$PROJECT_ROOT/build/reports/container-matrix"
    local markdown_report="$report_dir/summary.md"
    local json_report="$report_dir/summary.json"
    local i

    mkdir -p "$report_dir"

    {
        echo "# Container Matrix Summary"
        echo
        echo "- Command: \`$(original_command)\`"
        echo "- Started: $start_time"
        echo "- Finished: $end_time"
        echo "- Filters: libc=$LIBC, arch=$ARCH, jdk=$JDK_VERSION, config=$CONFIG"
        echo "- Totals: total=$MATRIX_TOTAL, passed=$passed, failed=$failed, skipped=$skipped, cancelled=$cancelled"
        echo
        echo '```text'
        print_matrix_status_table emoji
        echo '```'
        echo
        print_matrix_legend
        print_failed_cells
        echo
        echo "## Cells"
        for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
            echo "- libc=${MATRIX_CELL_LIBCS[$i]}, arch=${MATRIX_CELL_ARCHES[$i]}, jdk=${MATRIX_CELL_JDKS[$i]}, config=${MATRIX_CELL_CONFIGS[$i]}, status=${MATRIX_CELL_STATUSES[$i]}, exit_code=${MATRIX_CELL_EXIT_CODES[$i]}, reason=${MATRIX_CELL_REASONS[$i]:-}"
        done
    } > "$markdown_report"

    {
        echo "{"
        printf '  "command": "%s",\n' "$(json_escape "$(original_command)")"
        printf '  "started": "%s",\n' "$(json_escape "$start_time")"
        printf '  "finished": "%s",\n' "$(json_escape "$end_time")"
        printf '  "filters": {"libc": "%s", "arch": "%s", "jdk": "%s", "config": "%s"},\n' \
            "$(json_escape "$LIBC")" "$(json_escape "$ARCH")" "$(json_escape "$JDK_VERSION")" "$(json_escape "$CONFIG")"
        printf '  "totals": {"total": %d, "passed": %d, "failed": %d, "skipped": %d, "cancelled": %d},\n' \
            "$MATRIX_TOTAL" "$passed" "$failed" "$skipped" "$cancelled"
        echo '  "cells": ['
        for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
            printf '    {"libc": "%s", "arch": "%s", "jdk": "%s", "config": "%s", "status": "%s", "exit_code": %s, "reason": "%s"}' \
                "$(json_escape "${MATRIX_CELL_LIBCS[$i]}")" \
                "$(json_escape "${MATRIX_CELL_ARCHES[$i]}")" \
                "$(json_escape "${MATRIX_CELL_JDKS[$i]}")" \
                "$(json_escape "${MATRIX_CELL_CONFIGS[$i]}")" \
                "$(json_escape "${MATRIX_CELL_STATUSES[$i]}")" \
                "${MATRIX_CELL_EXIT_CODES[$i]}" \
                "$(json_escape "${MATRIX_CELL_REASONS[$i]:-}")"
            if (( i < ${#MATRIX_CELL_LIBCS[@]} - 1 )); then
                echo ","
            else
                echo
            fi
        done
        echo "  ]"
        echo "}"
    } > "$json_report"

    echo ">>> Matrix reports written:"
    echo ">>>   $markdown_report"
    echo ">>>   $json_report"
}

confirm_matrix_run() {
    local answer

    if $RUN_MATRIX; then
        return 0
    fi

    if [[ -t 0 ]]; then
        echo
        read -r -p "Run this matrix? [y/N] " answer
        case "$answer" in
            y|Y|yes|YES)
                return 0
                ;;
            *)
                echo "Preview only. Matrix was not run."
                return 1
                ;;
        esac
    fi

    echo
    echo "Preview only. Add --run to execute non-interactively."
    return 1
}

run_matrix() {
    local i j command exit_code
    local passed=0 failed=0 skipped=$MATRIX_SKIPPED cancelled=0 overall_exit=0
    local start_time end_time

    if ! command -v "$CONTAINER_RUNTIME" >/dev/null 2>&1; then
        echo "Error: container runtime '$CONTAINER_RUNTIME' not found"
        echo "Use --container to select the runtime, e.g. $0 --container=docker ..."
        exit 1
    fi

    start_time=$(date -u +"%Y-%m-%dT%H:%M:%SZ")
    set +e
    for ((i = 0; i < ${#MATRIX_CELL_LIBCS[@]}; i++)); do
        if [[ "${MATRIX_CELL_STATUSES[$i]}" == "skipped" ]]; then
            continue
        fi

        echo
        echo ">>> Matrix cell $((i + 1))/${#MATRIX_CELL_LIBCS[@]}: libc=${MATRIX_CELL_LIBCS[$i]} arch=${MATRIX_CELL_ARCHES[$i]} jdk=${MATRIX_CELL_JDKS[$i]} config=${MATRIX_CELL_CONFIGS[$i]}"
        command=("$SCRIPT_DIR/run-containers-tests.sh"
            "--libc=${MATRIX_CELL_LIBCS[$i]}"
            "--arch=${MATRIX_CELL_ARCHES[$i]}"
            "--jdk=${MATRIX_CELL_JDKS[$i]}"
            "--config=${MATRIX_CELL_CONFIGS[$i]}")
        if [[ ${#PASS_THROUGH_ARGS[@]} -gt 0 ]]; then
            command+=("${PASS_THROUGH_ARGS[@]}")
        fi
        "${command[@]}"
        exit_code=$?

        MATRIX_CELL_EXIT_CODES[$i]=$exit_code
        if [[ $exit_code -eq 0 ]]; then
            MATRIX_CELL_STATUSES[$i]="passed"
            ((passed += 1))
        else
            MATRIX_CELL_STATUSES[$i]="failed"
            ((failed += 1))
            overall_exit=1
            if $FAIL_FAST; then
                echo ">>> Stopping after first failure because --fail-fast is set"
                for ((j = i + 1; j < ${#MATRIX_CELL_LIBCS[@]}; j++)); do
                    if [[ "${MATRIX_CELL_STATUSES[$j]}" == "pending" ]]; then
                        MATRIX_CELL_STATUSES[$j]="cancelled"
                        MATRIX_CELL_REASONS[$j]="not run because --fail-fast stopped after an earlier failure"
                        ((cancelled += 1))
                    fi
                done
                break
            fi
        fi
    done
    set -e

    end_time=$(date -u +"%Y-%m-%dT%H:%M:%SZ")
    write_matrix_reports "$start_time" "$end_time" "$passed" "$failed" "$skipped" "$cancelled"

    echo
    echo "=== Matrix Result ==="
    echo "Passed:  $passed"
    echo "Failed:  $failed"
    echo "Skipped: $skipped"
    echo "Cancelled: $cancelled"
    echo "====================="
    echo
    print_matrix_status_table emoji
    echo
    print_matrix_legend
    print_failed_cells

    exit "$overall_exit"
}

usage() {
    awk 'NR >= 4 { if ($0 !~ /^#/) exit; sub(/^# ?/, ""); print }' "$0"
    exit 0
}

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --libc=*)
            LIBC="${1#*=}"
            LIBC_SET=true
            shift
            ;;
        --jdk=*)
            JDK_VERSION="${1#*=}"
            JDK_SET=true
            shift
            ;;
        --arch=*)
            ARCH="${1#*=}"
            ARCH_SET=true
            shift
            ;;
        --config=*)
            CONFIG="${1#*=}"
            CONFIG_SET=true
            shift
            ;;
        --container=*)
            CONTAINER_RUNTIME="${1#*=}"
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --tests=*)
            TESTS="${1#*=}"
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --test-max-heap=*)
            TEST_MAX_HEAP="${1#*=}"
            TEST_MAX_HEAP_SET=true
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --shell)
            SHELL_MODE=true
            shift
            ;;
        --mount)
            MOUNT_MODE=true
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --gtest)
            GTEST_ENABLED=true
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --gtest-task=*)
            GTEST_TASK="${1#*=}"
            GTEST_ENABLED=true
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --rebuild)
            REBUILD=true
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --rebuild-base)
            REBUILD_BASE=true
            PASS_THROUGH_ARGS+=("$1")
            shift
            ;;
        --coverage-out=*)
            COVERAGE_OUT="${1#*=}"
            COVERAGE_OUT_SET=true
            shift
            ;;
        --matrix)
            MATRIX_MODE=true
            shift
            ;;
        --run)
            RUN_MATRIX=true
            shift
            ;;
        --fail-fast)
            FAIL_FAST=true
            shift
            ;;
        --help|-h)
            usage
            ;;
        *)
            echo "Unknown option: $1"
            usage
            ;;
    esac
done

if $MATRIX_MODE; then
    if ! $LIBC_SET; then
        LIBC="all"
    fi
    if ! $JDK_SET; then
        JDK_VERSION="all"
    fi
    if ! $ARCH_SET; then
        ARCH="all"
    fi
    if ! $CONFIG_SET; then
        CONFIG="all"
    fi
fi

# Auto-detect architecture only when neither --arch nor --matrix selected it.
if ! $ARCH_SET && ! $MATRIX_MODE; then
    ARCH=$(detect_arch)
fi

if [[ "$CONTAINER_RUNTIME" != "podman" && "$CONTAINER_RUNTIME" != "docker" ]]; then
    echo "Error: --container must be 'podman' or 'docker'"
    exit 1
fi

if [[ -n "$GTEST_TASK" && -n "$TESTS" ]]; then
    echo "Error: --tests cannot be combined with --gtest-task"
    exit 1
fi

# A colon splits "host:container" in the -v mount arguments.
reject_colon() {
    if [[ "$2" == *:* ]]; then
        echo "Error: $1 ($2) must not contain a colon" >&2
        exit 1
    fi
}
reject_colon "the project directory" "$PROJECT_ROOT"

# The pattern reaches the container as an environment variable, never as command text,
# so any character is safe except a newline, which would split a cell.properties line.
if [[ "$TESTS" == *$'\n'* ]]; then
    echo "Error: --tests must not contain a newline"
    exit 1
fi
# The size is spliced into the Gradle command text, so only a plain JVM size is accepted.
if $TEST_MAX_HEAP_SET && [[ ! "$TEST_MAX_HEAP" =~ ^[1-9][0-9]*[kKmMgG]$ ]]; then
    echo "Error: --test-max-heap must be a JVM heap size such as 1536m or 2g"
    exit 1
fi

if $COVERAGE_OUT_SET; then
    if [[ -z "$COVERAGE_OUT" ]]; then
        echo "Error: --coverage-out needs a directory"
        exit 1
    fi
    if $SHELL_MODE || $MOUNT_MODE || $MATRIX_MODE || $CONFIG_SET || [[ -n "$GTEST_TASK" ]]; then
        echo "Error: --coverage-out cannot be combined with --shell, --mount, --matrix, --config or --gtest-task"
        exit 1
    fi
    # coverageReport depends on gtestCoverage.
    GTEST_ENABLED=true
fi

MATRIX_LIBCS_TEXT=$(expand_dimension "$LIBC" "libc" glibc musl)
MATRIX_ARCHES_TEXT=$(expand_dimension "$ARCH" "arch" x64 aarch64)
MATRIX_JDKS_TEXT=$(expand_jdk_dimension "$JDK_VERSION")
MATRIX_CONFIGS_TEXT=$(expand_dimension "$CONFIG" "config" debug release asan tsan)
read_string_into_array MATRIX_LIBCS "$MATRIX_LIBCS_TEXT"
read_string_into_array MATRIX_ARCHES "$MATRIX_ARCHES_TEXT"
read_string_into_array MATRIX_JDKS "$MATRIX_JDKS_TEXT"
read_string_into_array MATRIX_CONFIGS "$MATRIX_CONFIGS_TEXT"
prepare_matrix_cells

if [[ "$GTEST_TASK" == :* ]] && { (( MATRIX_TOTAL > 1 || MATRIX_RUNNABLE > 1 )) || $MATRIX_MODE; }; then
    echo "Error: full --gtest-task paths are not supported with matrix runs. Use a short task name such as --gtest-task=elfparser_ut and select configurations with --config."
    exit 1
fi

if (( MATRIX_RUNNABLE == 0 )); then
    print_matrix_preview
    echo
    echo "Error: matrix has no runnable cells"
    exit 1
fi

if (( MATRIX_TOTAL > 1 || MATRIX_RUNNABLE > 1 )) || $MATRIX_MODE; then
    if [[ -n "$COVERAGE_OUT" ]]; then
        echo "Error: --coverage-out runs a single cell; select one libc, arch and jdk"
        exit 1
    fi
    if $SHELL_MODE; then
        echo "Error: --shell is interactive and is not supported with matrix runs. Run a single cell without matrix dimensions instead."
        exit 1
    fi
    print_matrix_preview
    if confirm_matrix_run; then
        run_matrix
    fi
    exit 0
fi

if $FAIL_FAST; then
    echo "Error: --fail-fast is only valid when the command expands to a matrix"
    exit 1
fi

if ! command -v "$CONTAINER_RUNTIME" >/dev/null 2>&1; then
    echo "Error: container runtime '$CONTAINER_RUNTIME' not found"
    echo "Use --container to select the runtime, e.g. $0 --container=docker ..."
    exit 1
fi

LIBC="${MATRIX_CELL_LIBCS[0]}"
ARCH="${MATRIX_CELL_ARCHES[0]}"
JDK_VERSION="${MATRIX_CELL_JDKS[0]}"
CONFIG="${MATRIX_CELL_CONFIGS[0]}"
if [[ -n "$COVERAGE_OUT" ]]; then
    CONFIG="coverage"
    mkdir -p "$COVERAGE_OUT"
    COVERAGE_OUT="$(cd "$COVERAGE_OUT" && pwd)"
    reject_colon "--coverage-out" "$COVERAGE_OUT"
    # A cell builds the committed HEAD of a clone, so uncommitted edits and new files would be silently
    # missing while cell.properties still records HEAD. An output directory inside the checkout holds
    # this script's own earlier export, which is not a source change.
    COVERAGE_STATUS_PATHS=(.)
    coverage_out_physical="$(cd "$COVERAGE_OUT" && pwd -P)"
    project_root_physical="$(cd "$PROJECT_ROOT" && pwd -P)"
    if [[ "$coverage_out_physical" == "$project_root_physical/"* ]]; then
        COVERAGE_STATUS_PATHS+=(":(exclude,literal)${coverage_out_physical#"$project_root_physical/"}")
    fi
    if [[ -n "$(git -C "$PROJECT_ROOT" status --porcelain -- "${COVERAGE_STATUS_PATHS[@]}")" ]]; then
        echo "Error: the source tree has uncommitted or untracked files; a coverage cell measures the committed HEAD." >&2
        echo "Commit or stash them first." >&2
        exit 1
    fi
    # The directory is cleaned below and by the in-container export, so it must be empty
    # or an earlier export (--coverage-out=ddprof-lib/build must not wipe build output).
    # .coverage-cell marks an earlier export. Only the host creates it and nothing removes
    # it, so it stays host-owned and survives a partial cleanup of root-owned files.
    if [[ -n "$(ls -A "$COVERAGE_OUT")" && ! -f "$COVERAGE_OUT/.coverage-cell" ]]; then
        echo "Error: --coverage-out $COVERAGE_OUT is neither empty nor an earlier coverage export" >&2
        exit 1
    fi
    touch "$COVERAGE_OUT/.coverage-cell"
    # A run that dies before the in-container export must not leave the previous one.
    # Best effort: a rootful container's files are root-owned, and its export, which
    # runs as root, clears them again. cell.properties goes first: it is the file that
    # marks a complete export.
    rm -f "$COVERAGE_OUT/cell.properties" "$COVERAGE_OUT/.cell.properties.tmp" 2>/dev/null || true
    rm -rf "$COVERAGE_OUT/reports" "$COVERAGE_OUT/jacoco" "$COVERAGE_OUT/classes" 2>/dev/null || true
fi

# Parse JDK version and variant (e.g., "21-j9" -> version="21", variant="j9")
JDK_BASE_VERSION="${JDK_VERSION%%-*}"
JDK_VARIANT="${JDK_VERSION#*-}"
if [[ "$JDK_VARIANT" == "$JDK_VERSION" ]]; then
    JDK_VARIANT=""  # No variant specified
fi

# Get JDK URL based on variant and libc
JDK_SHA256=""
if [[ "$JDK_VARIANT" == "j9" ]]; then
    if [[ "$LIBC" == "musl" ]]; then
        echo "Error: J9/OpenJ9 is not available for musl libc"
        exit 1
    fi
    JDK_URL=$(get_j9_jdk_url "$JDK_BASE_VERSION" "$ARCH")
elif [[ "$JDK_VARIANT" == "graal" ]]; then
    if [[ "$LIBC" == "musl" ]]; then
        echo "Error: GraalVM is not available for musl libc"
        exit 1
    fi
    JDK_URL=$(get_graal_jdk_url "$JDK_BASE_VERSION" "$ARCH")
elif [[ "$JDK_VARIANT" == "zing" ]]; then
    if [[ "$LIBC" == "musl" ]]; then
        echo "Error: Zing is not available for musl libc"
        exit 1
    fi
    JDK_URL=$(get_zing_jdk_url "$JDK_BASE_VERSION" "$ARCH")
    JDK_SHA256=$(get_zing_jdk_sha256 "$JDK_BASE_VERSION" "$ARCH")
elif [[ "$LIBC" == "musl" ]]; then
    JDK_URL=$(get_musl_jdk_url "$JDK_BASE_VERSION" "$ARCH")
else
    JDK_URL=$(get_glibc_jdk_url "$JDK_BASE_VERSION" "$ARCH")
fi

if [[ -z "$JDK_URL" ]]; then
    echo "Error: --jdk must be one of: 8, 11, 17, 21, 25, 8-j9, 11-j9, 17-j9, 21-j9, 17-graal, 21-graal, 25-graal, 17-zing, 21-zing"
    exit 1
fi

# Image names for caching. Zing images carry the pinned JDK digest in the tag:
# an installer pin update must not silently reuse an image built with the old
# JDK (the SHA-256 check only runs at image-build time).
BASE_IMAGE_NAME="${BASE_IMAGE_PREFIX}:${LIBC}-${ARCH}"
if [[ "$JDK_VARIANT" == "zing" ]]; then
    IMAGE_NAME="${IMAGE_PREFIX}:${LIBC}-jdk${JDK_VERSION}-${ARCH}-${JDK_SHA256:0:8}"
else
    IMAGE_NAME="${IMAGE_PREFIX}:${LIBC}-jdk${JDK_VERSION}-${ARCH}"
fi

# Container platform for cross-architecture support
CONTAINER_PLATFORM=""
if [[ "$ARCH" == "aarch64" ]]; then
    CONTAINER_PLATFORM="--platform linux/arm64"
elif [[ "$ARCH" == "x64" ]]; then
    CONTAINER_PLATFORM="--platform linux/amd64"
fi

echo "=== Container Test Runner ==="
echo "LIBC:       $LIBC"
echo "Build JDK:  21 (Gradle 9 requirement)"
echo "Test JDK:   $JDK_VERSION"
echo "Arch:       $ARCH"
echo "Config:     $CONFIG"
echo "Runtime:    $CONTAINER_RUNTIME"
if [[ -n "$GTEST_TASK" ]]; then
    echo "GTest task: $GTEST_TASK"
fi
echo "Tests:      ${TESTS:-<all>}"
echo "GTest:      $(if $GTEST_ENABLED; then echo 'enabled'; else echo 'disabled'; fi)"
echo "Mode:       $(if $SHELL_MODE; then echo 'shell'; else echo 'test'; fi)"
echo "Source:     $(if $MOUNT_MODE; then echo 'mount (local)'; else echo 'clone (clean)'; fi)"
echo "Base Image: $BASE_IMAGE_NAME"
echo "Image:      $IMAGE_NAME"
echo "=========================="

# Temporary directories, removed on exit. SOURCE_CLONE_DIR is set only in clone mode.
DOCKERFILE_DIR=""
SOURCE_CLONE_DIR=""
cleanup() {
    rm -rf ${DOCKERFILE_DIR:+"$DOCKERFILE_DIR"} ${SOURCE_CLONE_DIR:+"$SOURCE_CLONE_DIR"}
}
trap cleanup EXIT

# Create temporary Dockerfile directory
DOCKERFILE_DIR=$(mktemp -d)

# Clone before the image build, so that a checkout clone mode cannot use fails fast.
if ! $MOUNT_MODE; then
    clone_source_for_container
fi

# Copy gradle wrapper for caching
cp "$PROJECT_ROOT/gradlew" "$DOCKERFILE_DIR/"
cp -r "$PROJECT_ROOT/gradle" "$DOCKERFILE_DIR/"

# ========== Build Base Image (if needed) ==========
BASE_IMAGE_EXISTS=false
if [[ "$REBUILD" == "false" && "$REBUILD_BASE" == "false" ]]; then
    if "$CONTAINER_RUNTIME" image inspect "$BASE_IMAGE_NAME" >/dev/null 2>&1; then
        BASE_IMAGE_EXISTS=true
        echo ">>> Using cached base image: $BASE_IMAGE_NAME"
    fi
fi

if [[ "$BASE_IMAGE_EXISTS" == "false" ]]; then
    echo ">>> Building base image: $BASE_IMAGE_NAME"

    if [[ "$LIBC" == "musl" ]]; then
        cat > "$DOCKERFILE_DIR/Dockerfile.base" <<'EOF'
FROM alpine:3.21

# Install build dependencies
# - linux-headers provides linux/limits.h
# - compiler-rt provides sanitizer runtimes (ASan, TSan) for clang
# - llvm provides libFuzzer
# - openssh-client for git clone over SSH
# - py3-pip + gcovr for :ddprof-lib:coverageReport (-PenableCoverage); Alpine
#   doesn't package gcovr, so it comes from PyPI
RUN apk update && \
    apk add --no-cache \
        curl wget bash make g++ clang git jq cmake coreutils \
        gtest-dev gmock tar binutils musl-dbg linux-headers \
        compiler-rt llvm openssh-client gdb py3-pip && \
    pip install --no-cache-dir --break-system-packages gcovr

# Set up Gradle cache directory
ENV GRADLE_USER_HOME=/gradle-cache
RUN mkdir -p /gradle-cache

WORKDIR /workspace
EOF
    else
        # libclang-rt-dev is only available on x64, not arm64
        if [[ "$ARCH" == "x64" ]]; then
            CLANG_RT_PKG="libclang-dev"
        else
            CLANG_RT_PKG=""
        fi
        # On aarch64, install clang-17 + libclang-rt-17-dev from the LLVM apt repository.
        # GCC 11's libtsan only knows 39-bit VMA; the linuxkit kernel (Docker Desktop)
        # uses 48-bit VMA, so GCC 11's TSan crashes with "unexpected memory mapping".
        # Clang-17's compiler-rt TSan runtime handles both 39-bit and 48-bit VMA.
        # libclang-rt-17-dev provides libclang_rt.tsan-aarch64.{a,so} that clang-17
        # needs when linking executables with -fsanitize=thread.
        if [[ "$ARCH" == "aarch64" ]]; then
            CLANG17_BLOCK='
# Install clang-17 + compiler-rt for TSan 48-bit VMA support (aarch64 only)
RUN wget -qO- https://apt.llvm.org/llvm-snapshot.gpg.key \
        | gpg --dearmor -o /etc/apt/trusted.gpg.d/llvm.gpg \
    && echo "deb http://apt.llvm.org/jammy/ llvm-toolchain-jammy-17 main" \
        > /etc/apt/sources.list.d/llvm.list \
    && apt-get update \
    && apt-get install -y --no-install-recommends clang-17 libclang-rt-17-dev \
    && rm -rf /var/lib/apt/lists/*'
        else
            CLANG17_BLOCK=''
        fi
        cat > "$DOCKERFILE_DIR/Dockerfile.base" <<EOF
FROM ubuntu:22.04

# Avoid interactive prompts
ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies
# - libasan/libtsan for GCC sanitizers
# - libclang-rt-dev for clang sanitizers and libFuzzer (x64 only)
# - gnupg for LLVM apt key import
# - openssh-client for git clone over SSH
# - python3-pip + gcovr for :ddprof-lib:coverageReport (-PenableCoverage); the
#   distro's gcovr 5.0 predates flags the report task passes, so use PyPI's
# - llvm for the unversioned llvm-cov that coverageReport pairs with the
#   unversioned clang++ (the clang package doesn't pull it in)
RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        curl wget gnupg bash make g++ clang git jq cmake \
        libgtest-dev libgmock-dev tar binutils libc6-dbg \
        ca-certificates linux-libc-dev \
        libasan6 libtsan0 ${CLANG_RT_PKG} openssh-client build-essential gdb python3-pip llvm && \
    rm -rf /var/lib/apt/lists/* && \
    pip3 install --no-cache-dir gcovr
${CLANG17_BLOCK}

# Set up Gradle cache directory
ENV GRADLE_USER_HOME=/gradle-cache
RUN mkdir -p /gradle-cache

WORKDIR /workspace
EOF
    fi

    "$CONTAINER_RUNTIME" build $CONTAINER_PLATFORM -t "$BASE_IMAGE_NAME" -f "$DOCKERFILE_DIR/Dockerfile.base" "$DOCKERFILE_DIR"
    echo ">>> Base image built: $BASE_IMAGE_NAME"
fi

# ========== Get Build JDK URL (always JDK 21 for Gradle 9) ==========
# Gradle 9 requires JDK 17+ to run; we use JDK 21 (LTS) as the build JDK
BUILD_JDK_VERSION="21"
if [[ "$LIBC" == "musl" ]]; then
    BUILD_JDK_URL=$(get_musl_jdk_url "$BUILD_JDK_VERSION" "$ARCH")
else
    BUILD_JDK_URL=$(get_glibc_jdk_url "$BUILD_JDK_VERSION" "$ARCH")
fi

# ========== Build JDK Image (if needed) ==========
IMAGE_EXISTS=false
# A JDK image cached on top of an older base image would hide the rebuilt base's packages
# (e.g. gcovr), so it is reused only when its label names the current base image ID;
# an image without the label is rebuilt.
BASE_IMAGE_ID=$("$CONTAINER_RUNTIME" image inspect --format '{{.Id}}' "$BASE_IMAGE_NAME")
if [[ "$REBUILD" == "false" && "$REBUILD_BASE" == "false" ]]; then
    IMAGE_BASE_ID=$("$CONTAINER_RUNTIME" image inspect \
        --format '{{index .Config.Labels "java-profiler.base-id"}}' "$IMAGE_NAME" 2>/dev/null || true)
    if [[ -n "$BASE_IMAGE_ID" && "$IMAGE_BASE_ID" == "$BASE_IMAGE_ID" ]]; then
        IMAGE_EXISTS=true
        echo ">>> Using cached image: $IMAGE_NAME"
    elif [[ -n "$IMAGE_BASE_ID" ]] || "$CONTAINER_RUNTIME" image inspect "$IMAGE_NAME" >/dev/null 2>&1; then
        echo ">>> Cached image $IMAGE_NAME was not built on the current $BASE_IMAGE_NAME; rebuilding"
    fi
fi

if [[ "$IMAGE_EXISTS" == "false" ]]; then
    echo ">>> Building JDK image: $IMAGE_NAME"
    echo ">>> Build JDK (for Gradle): $BUILD_JDK_VERSION"
    echo ">>> Test JDK: $JDK_VERSION"

    # Determine if we need two JDKs or just one
    if [[ "$JDK_BASE_VERSION" == "$BUILD_JDK_VERSION" && -z "$JDK_VARIANT" ]]; then
        # Test JDK is same as build JDK - use single installation
        cat > "$DOCKERFILE_DIR/Dockerfile" <<EOF
FROM $BASE_IMAGE_NAME

# Download and install JDK (used for both build and test)
RUN mkdir -p /jdk && \\
    wget -q "$JDK_URL" -O /tmp/jdk.tar.gz && \\
    tar xzf /tmp/jdk.tar.gz -C /jdk --strip-components=1 && \\
    rm /tmp/jdk.tar.gz

# Set JDK environment (same JDK for build and test)
ENV JAVA_HOME=/jdk
ENV JAVA_TEST_HOME=/jdk
ENV PATH="/jdk/bin:\$PATH"

# Verify JDK installation
RUN java -version

# Pre-cache Gradle wrapper
COPY gradlew /tmp/gradle-setup/
COPY gradle /tmp/gradle-setup/gradle
RUN cd /tmp/gradle-setup && \\
    chmod +x gradlew && \\
    ./gradlew --version && \\
    rm -rf /tmp/gradle-setup

WORKDIR /workspace
EOF
    else
        JDK_SHA_CHECK=""
        if [[ -n "$JDK_SHA256" ]]; then
            JDK_SHA_CHECK="    echo \"$JDK_SHA256  /tmp/jdk-test.tar.gz\" | sha256sum -c - && \\"$'\n'
        fi
        # Different JDKs for build and test
        cat > "$DOCKERFILE_DIR/Dockerfile" <<EOF
FROM $BASE_IMAGE_NAME

# Download and install Build JDK (JDK $BUILD_JDK_VERSION for Gradle 9)
RUN mkdir -p /jdk-build && \\
    wget -q "$BUILD_JDK_URL" -O /tmp/jdk-build.tar.gz && \\
    tar xzf /tmp/jdk-build.tar.gz -C /jdk-build --strip-components=1 && \\
    rm /tmp/jdk-build.tar.gz

# Download and install Test JDK (JDK $JDK_VERSION)
RUN mkdir -p /jdk-test && \\
    wget -q "$JDK_URL" -O /tmp/jdk-test.tar.gz && \\
${JDK_SHA_CHECK}    tar xzf /tmp/jdk-test.tar.gz -C /jdk-test --strip-components=1 && \\
    rm /tmp/jdk-test.tar.gz

# Set JDK environment
# JAVA_HOME = Build JDK (for running Gradle)
# JAVA_TEST_HOME = Test JDK (for running tests)
ENV JAVA_HOME=/jdk-build
ENV JAVA_TEST_HOME=/jdk-test
ENV PATH="/jdk-build/bin:\$PATH"

# Verify JDK installations
RUN echo "Build JDK:" && java -version
RUN echo "Test JDK:" && /jdk-test/bin/java -version

# Pre-cache Gradle wrapper
COPY gradlew /tmp/gradle-setup/
COPY gradle /tmp/gradle-setup/gradle
RUN cd /tmp/gradle-setup && \\
    chmod +x gradlew && \\
    ./gradlew --version && \\
    rm -rf /tmp/gradle-setup

WORKDIR /workspace
EOF
    fi

    "$CONTAINER_RUNTIME" build $CONTAINER_PLATFORM --label "java-profiler.base-id=$BASE_IMAGE_ID" \
        -t "$IMAGE_NAME" -f "$DOCKERFILE_DIR/Dockerfile" "$DOCKERFILE_DIR"
    echo ">>> JDK image built: $IMAGE_NAME"
fi

# ========== Run Tests ==========

# Build gradle test command
# Capitalize first letter for gradle task names (testDebug, testAsan, etc.)
# Note: -Ptests property works uniformly across all platforms (glibc, musl, macOS)
CONFIG_CAPITALIZED="$(tr '[:lower:]' '[:upper:]' <<< ${CONFIG:0:1})${CONFIG:1}"
if [[ -n "$COVERAGE_OUT" ]]; then
    GRADLE_CMD="./gradlew -PCI -PenableCoverage :ddprof-lib:coverageReport"
    if [[ -n "$TESTS" ]]; then
        GRADLE_CMD="$GRADLE_CMD -Ptests=\"\$TESTS_FILTER\""
    fi
elif [[ -n "$GTEST_TASK" ]]; then
    if [[ "$GTEST_TASK" == :* ]]; then
        GRADLE_CMD="./gradlew -PCI -PkeepJFRs $GTEST_TASK"
    else
        GRADLE_CMD="./gradlew -PCI -PkeepJFRs :ddprof-lib:gtest${CONFIG_CAPITALIZED}_${GTEST_TASK}"
    fi
else
    GRADLE_CMD="./gradlew -PCI -PkeepJFRs :ddprof-test:test${CONFIG_CAPITALIZED}"
    if [[ -n "$TESTS" ]]; then
        # Quoted for the container shell, which reads the pattern from $TESTS_FILTER.
        GRADLE_CMD="$GRADLE_CMD -Ptests=\"\$TESTS_FILTER\""
    fi
    if ! $GTEST_ENABLED; then
        GRADLE_CMD="$GRADLE_CMD -Pskip-gtest"
    fi
fi
# On aarch64 glibc, TSan needs clang-17's embedded runtime (supports 48-bit VMA).
# GCC 11's libtsan is linked by default but only knows 39-bit VMA, causing a crash.
if [[ "$CONFIG" == "tsan" ]] && [[ "$ARCH" == "aarch64" ]] && [[ "$LIBC" == "glibc" ]]; then
    GRADLE_CMD="$GRADLE_CMD -Pnative.forceCompiler=clang++-17"
fi
if [[ -n "$TEST_MAX_HEAP" ]]; then
    GRADLE_CMD="$GRADLE_CMD -PtestMaxHeap=$TEST_MAX_HEAP"
fi
GRADLE_CMD="$GRADLE_CMD --no-daemon --parallel --no-watch-fs"
# A cache hit would restore a coverage test task's .exec data without running the native library,
# so the Java tests' .gcda counts would be missing from the C++ report.
[[ -n "$COVERAGE_OUT" ]] || GRADLE_CMD="$GRADLE_CMD --build-cache"

# Coverage mode: replace DIR's previous export with this run's reports, JaCoCo .exec files
# and their classes, also after a Gradle failure (coverageReport writes both reports
# first). No single quotes: the command runs through eval inside '...'.
if [[ -n "$COVERAGE_OUT" ]]; then
    # cell.properties is written last, through a rename, so it exists only after a complete export.
    COVERAGE_EXPORT="cd /workspace && rm -rf /coverage-out/cell.properties /coverage-out/.cell.properties.tmp /coverage-out/reports /coverage-out/jacoco /coverage-out/classes"
    COVERAGE_EXPORT="$COVERAGE_EXPORT && { [ ! -d ddprof-lib/build/reports/coverage ] || cp -r ddprof-lib/build/reports/coverage /coverage-out/reports; }"
    COVERAGE_EXPORT="$COVERAGE_EXPORT && { [ ! -d ddprof-test/build/jacoco ] || cp -r ddprof-test/build/jacoco /coverage-out/jacoco; }"
    COVERAGE_EXPORT="$COVERAGE_EXPORT && { [ ! -d ddprof-lib/build/classes/java/main ] || cp -r ddprof-lib/build/classes/java/main /coverage-out/classes; }"
    COVERAGE_EXPORT="$COVERAGE_EXPORT && printf \"libc=%s\\narch=%s\\njdk=%s\\ntests=%s\\ncommit=%s\\ngradle_exit=%s\\n\" $LIBC $ARCH $JDK_VERSION \"\$TESTS_FILTER\" \"\$(git rev-parse HEAD)\" \$rc > /coverage-out/.cell.properties.tmp && mv -f /coverage-out/.cell.properties.tmp /coverage-out/cell.properties"
    # A failed export must not pass as a clean cell.
    GRADLE_CMD="{ rc=0; $GRADLE_CMD || rc=\$?; { $COVERAGE_EXPORT; } || { [ \$rc -ne 0 ] || rc=70; }; exit \$rc; }"
fi

# Local Zing Java runs go through the CI quarantine classifier: the known
# PROF-17119 test failures would otherwise fail every local Zing suite even
# when nothing else is wrong. Same cell name shape as CI (glibc-21-zing-debug-amd64);
# MAX_ATTEMPTS=1 keeps the full-suite retry off, matching the CI Zing cells.
if [[ "$JDK_VERSION" == *-zing && -z "$GTEST_TASK" ]]; then
    case "$ARCH" in
        x64)    CELL_ARCH="amd64" ;;
        aarch64) CELL_ARCH="aarch64" ;;
    esac
    QUARANTINE_CELL="${LIBC}-${JDK_VERSION}-${CONFIG}-${CELL_ARCH}"
    # Same 2048m heap as the CI Zing functional jobs: Zing keeps its 512m
    # PermGen inside -Xmx, and the full JFR-parsing suite exhausts 1024m
    # total on high-core hosts.
    GRADLE_CMD="MAX_ATTEMPTS=1 ./.github/scripts/run_tests_with_retry.sh ${QUARANTINE_CELL} -- ${GRADLE_CMD} -PtestMaxHeap=2048m"
    # run_tests_with_retry clears the shared evidence dirs before Gradle; in a
    # mounted developer checkout they may hold other runs' artifacts, so back
    # them up instead of letting the wrapper delete them. The backup runs
    # inside the test container — the same user that wrote the evidence — so
    # rootful runs cannot leave it unremovable for the next host-side rename.
    # Mount mode only: a clone-mode run happens in a disposable clone.
    if ! $SHELL_MODE && $MOUNT_MODE; then
        EVIDENCE_BACKUP='for evidence_path in ddprof-test/build/test-results flake-evidence ci-outcome build/logs/attempt.log; do
    if [ -e "$evidence_path" ]; then
        # A collision-proof backup name per invocation: two concurrent
        # mounted runs against the same checkout must not displace the
        # backup of the other run, and container pids repeat across runs;
        # mktemp guarantees the name is unique before the mv takes it.
        evidence_backup="$(mktemp "${evidence_path}.pre-zing.XXXXXXXX" 2>/dev/null)" || exit 1
        rm -f -- "$evidence_backup"
        if ! mv -T -- "$evidence_path" "$evidence_backup"; then
            rm -f -- "$evidence_backup"
            echo "Error: could not back up $evidence_path to $evidence_backup" >&2
            exit 1
        fi
        echo ">>> Backed up $evidence_path to $evidence_backup"
    fi
done'
        GRADLE_CMD="${EVIDENCE_BACKUP}
${GRADLE_CMD}"
    fi
fi

# On aarch64 glibc TSan: reduce ASLR entropy so TSan's shadow doesn't conflict with
# initial library load addresses. Requires --privileged for sysctl in the container.
# Do NOT set kernel.randomize_va_space=0: ld-linux-aarch64.so loads at 0x2000000000
# (TSan's shadow start) with full ASLR off.
SYSCTL_PREP=""
NEEDS_PRIVILEGED=false
if [[ "$CONFIG" == "tsan" ]] && [[ "$ARCH" == "aarch64" ]] && [[ "$LIBC" == "glibc" ]]; then
    SYSCTL_PREP="sysctl -w vm.mmap_rnd_bits=28 2>/dev/null || true && "
    NEEDS_PRIVILEGED=true
fi

# Build container run command base
# --pids-limit=-1: podman's default of 2048 processes makes the thread-heavy stress tests
# fail pthread_create with EAGAIN, which aborts the Java suite.
CONTAINER_CMD="$CONTAINER_RUNTIME run --rm --pids-limit=-1"
CONTAINER_VOLUME_RW_OPTIONS=""
CONTAINER_VOLUME_RO_OPTIONS=":ro"
if [[ "${CONTAINER_RUNTIME##*/}" == "podman" ]] && selinux_enforcing; then
    CONTAINER_VOLUME_RW_OPTIONS=":z"
    CONTAINER_VOLUME_RO_OPTIONS=":ro,z"
fi
if $SHELL_MODE; then
    CONTAINER_CMD="$CONTAINER_CMD -it --init --ulimit core=-1 --cap-add=SYS_PTRACE"
fi
if $NEEDS_PRIVILEGED; then
    CONTAINER_CMD="$CONTAINER_CMD --privileged"
fi
CONTAINER_CMD="$CONTAINER_CMD $CONTAINER_PLATFORM"
CONTAINER_CMD="$CONTAINER_CMD -e LIBC=$LIBC"
CONTAINER_CMD="$CONTAINER_CMD -e SANITIZER=$CONFIG"
CONTAINER_CMD="$CONTAINER_CMD -e TEST_CONFIGURATION=$LIBC/${JDK_VERSION}-$CONFIG-$ARCH"
CONTAINER_CMD="$CONTAINER_CMD -e GRADLE_USER_HOME=/gradle-cache"
if [[ -n "$TESTS" ]]; then
    printf -v CONTAINER_CMD '%s -e %q' "$CONTAINER_CMD" "TESTS_FILTER=$TESTS"
fi
if [[ -n "$COVERAGE_OUT" ]]; then
    # %q: the command is eval'd below, so a path with $, ` or " must stay literal.
    printf -v CONTAINER_CMD '%s -v %q' "$CONTAINER_CMD" "${COVERAGE_OUT}:/coverage-out${CONTAINER_VOLUME_RW_OPTIONS}"
fi

if $MOUNT_MODE; then
    # Mount mode: use local repo directly (faster, but may have stale artifacts)
    probe_source_mount "$PROJECT_ROOT" gradlew "$CONTAINER_VOLUME_RW_OPTIONS"
    CONTAINER_CMD="$CONTAINER_CMD -v \"$PROJECT_ROOT\":/workspace${CONTAINER_VOLUME_RW_OPTIONS}"
    CONTAINER_CMD="$CONTAINER_CMD $IMAGE_NAME"

    if $SHELL_MODE; then
        SHELL_CMD="/bin/bash"
    else
        SHELL_CMD="${SYSCTL_PREP}${GRADLE_CMD}"
    fi

    echo ""
    echo ">>> Running in container (mount mode)..."
    echo ">>> Command: $SHELL_CMD"
    eval "$CONTAINER_CMD /bin/bash -c '$SHELL_CMD'"
else
    # Clone mode: shallow clone for clean builds (default)
    # Mount the host-side clone of HEAD as source, then clone from it to /workspace
    probe_source_mount "$SOURCE_CLONE_DIR" .git/HEAD "$CONTAINER_VOLUME_RO_OPTIONS"
    CONTAINER_CMD="$CONTAINER_CMD -v \"$SOURCE_CLONE_DIR\":/source${CONTAINER_VOLUME_RO_OPTIONS}"
    CONTAINER_CMD="$CONTAINER_CMD $IMAGE_NAME"

    # Build clone and test command - clone from local mounted source.
    # With a rootful runtime (e.g. Docker) the container's root doesn't own the
    # host repo, and git refuses to clone it ("detected dubious ownership").
    # Trust exactly the mounted .git; the container is discarded. Passing
    # "-c safe.directory=..." to git clone is not enough (tested with git 2.34.1
    # in the glibc image), unlike for the commands in utils/compute-version.sh.
    SAFE_DIR_CMD="git config --global --add safe.directory /source/.git && "
    if $SHELL_MODE; then
        CLONE_CMD="${SAFE_DIR_CMD}git clone --depth 1 file:///source /workspace && cd /workspace && /bin/bash"
    else
        CLONE_CMD="${SAFE_DIR_CMD}git clone --depth 1 file:///source /workspace && cd /workspace && ${SYSCTL_PREP}${GRADLE_CMD}"
    fi

    echo ""
    echo ">>> Running in container (clone mode)..."
    echo ">>> Cloning from $SOURCE_CLONE_DIR to /workspace"
    eval "$CONTAINER_CMD /bin/bash -c '$CLONE_CMD'"
fi
