#!/bin/bash

set -euo pipefail

# install-prerequisites.sh - Set up prerequisites for integration tests
#
# This script installs and configures:
# - jbang (for jfr-shell)
# - Basic development tools
# - Creates output directories

# Colors for output
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

function log_info() {
  echo -e "${GREEN}[INFO]${NC} $*"
}

function log_warn() {
  echo -e "${YELLOW}[WARN]${NC} $*"
}

log_info "Installing prerequisites for integration tests..."

# Retry configuration
MAX_RETRIES=3
RETRY_DELAY=5

# ========================================
# 1. Install jbang (if not present)
# ========================================
if ! command -v jbang &> /dev/null; then
    log_info "Installing jbang..."

    # Download and install jbang with retry logic
    for attempt in $(seq 1 $MAX_RETRIES); do
        log_info "jbang installation attempt $attempt of $MAX_RETRIES..."
        if curl -Ls https://sh.jbang.dev | bash -s - app setup; then
            break
        fi
        if [ "$attempt" -lt $MAX_RETRIES ]; then
            log_warn "jbang installation failed, retrying in ${RETRY_DELAY}s..."
            sleep $RETRY_DELAY
            RETRY_DELAY=$((RETRY_DELAY * 2))
        else
            log_warn "jbang installation failed after $MAX_RETRIES attempts"
        fi
    done

    # Add to PATH for current session
    export PATH="$HOME/.jbang/bin:$PATH"

    # Verify installation
    if command -v jbang &> /dev/null; then
        JBANG_VERSION=$(jbang version 2>&1 | head -1 || true)
        log_info "jbang installed successfully: ${JBANG_VERSION}"
    else
        log_warn "jbang installation completed but not found in PATH"
        log_warn "Please ensure ~/.jbang/bin is in your PATH"
    fi
else
    JBANG_VERSION=$(jbang version 2>&1 | head -1 || true)
    log_info "jbang already installed: ${JBANG_VERSION}"
fi

# Add jbang trust for jfr-shell from btraceio
log_info "Adding jbang trust for btraceio catalog..."
jbang trust add https://github.com/btraceio/ 2>/dev/null || true

# Pre-install JDK 25 for jbang (required by jfr-shell and JFR fixture generation).
# Unset JAVA_HOME so jbang installs its own HotSpot JDK 25 instead of reusing an
# OpenJ9 JDK 25 under test, which does not support jdk.jfr.Recording.
log_info "Checking if JDK 25 is available for jbang..."
JBANG_JDKS=$(env -u JAVA_HOME jbang jdk list 2>&1 || true)
if printf '%s\n' "${JBANG_JDKS}" | grep -Eq '^[[:space:]]*25([[:space:]]|$)'; then
    log_info "JDK 25 already available for jbang"
    JDK25_INSTALLED=true
else
    log_info "Pre-installing JDK 25 for jbang (required by jfr-shell)..."
    JDK25_INSTALLED=false

    # Try jbang's built-in install first
    for attempt in $(seq 1 $MAX_RETRIES); do
        log_info "JDK 25 installation attempt $attempt of $MAX_RETRIES (via jbang)..."
        if env -u JAVA_HOME jbang jdk install 25 2>&1; then
            JDK25_INSTALLED=true
            log_info "JDK 25 installed for jbang"
            break
        fi
        if [ "$attempt" -lt $MAX_RETRIES ]; then
            log_warn "JDK 25 installation failed, retrying in ${RETRY_DELAY}s..."
            sleep $RETRY_DELAY
        fi
    done

    # Fallback: manually download from Adoptium if jbang failed (Foojay API down)
    if [ "$JDK25_INSTALLED" = "false" ]; then
        log_warn "jbang install failed (Foojay API may be down), trying direct Adoptium download..."

        # Detect architecture
        ARCH=$(uname -m)
        case "$ARCH" in
            x86_64|amd64) ADOPTIUM_ARCH="x64" ;;
            aarch64|arm64) ADOPTIUM_ARCH="aarch64" ;;
            *) log_warn "Unknown arch: $ARCH"; ADOPTIUM_ARCH="x64" ;;
        esac

        # Detect OS and libc
        if [ -f /etc/alpine-release ]; then
            ADOPTIUM_OS="alpine-linux"
        else
            ADOPTIUM_OS="linux"
        fi

        JBANG_JDK_DIR="$HOME/.jbang/cache/jdks/25"
        ADOPTIUM_URL="https://api.adoptium.net/v3/binary/latest/25/ga/${ADOPTIUM_OS}/${ADOPTIUM_ARCH}/jdk/hotspot/normal/eclipse"

        log_info "Downloading JDK 25 from Adoptium: $ADOPTIUM_URL"
        if curl -fsSL -o /tmp/jdk25.tar.gz "$ADOPTIUM_URL"; then
            mkdir -p "$JBANG_JDK_DIR"
            tar -xzf /tmp/jdk25.tar.gz -C "$JBANG_JDK_DIR" --strip-components=1
            rm -f /tmp/jdk25.tar.gz

            if [ -x "$JBANG_JDK_DIR/bin/java" ]; then
                JDK25_INSTALLED=true
                log_info "JDK 25 installed manually from Adoptium"
                "$JBANG_JDK_DIR/bin/java" -version 2>&1 | head -1 || true
            else
                log_warn "JDK 25 extraction failed"
            fi
        else
            log_warn "Failed to download JDK 25 from Adoptium"
        fi
    fi
fi

if [ "$JDK25_INSTALLED" = "false" ]; then
    log_warn "Failed to install JDK 25 for jbang"
    log_warn "JFR validation will be skipped"
    echo "JDK 25 not available for jbang (Foojay API may be down)" > /tmp/skip-jfr-validation
fi

# ========================================
# Pre-warm jfr-shell
# ========================================
# jafar-shell itself (io.btrace:jafar-shell) is resolved by jbang from Maven Central,
# which CI runners can't reach directly. Route jbang through the same internal Maven
# proxy Gradle already uses (MAVEN_REPOSITORY_PROXY) so resolution doesn't depend on
# public internet egress.
#
# test-validation/jfr-shell.java pins io.btrace:jafar-shell to an exact version
# (0.30.0): the jfr-shell@btraceio catalog alias re-resolves its launcher on every
# fresh runner and its pinned version moved upstream, silently switching versions
# under CI. Bump the pin in test-validation/jfr-shell.java deliberately, together
# with the probe and validation scripts.
#
# jafar-shell also has an optional pluggable "backend" system (io.btrace:jfr-shell-jafar
# / jfr-shell-jdk) resolved separately at runtime via its own embedded resolver, which
# does not go through jbang's --repos and so cannot be routed through the proxy. That's
# fine: the "open"+"show" flow used by validate-jfr-conformance.sh reads JFR files via
# jafar-shell's own bundled parser and never touches the backend system, so a missing
# backend does not affect real validation and must not be treated as fatal here.
JFR_SHELL_LAUNCHER="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../test-validation" && pwd)/jfr-shell.java"
if [ ! -f /tmp/skip-jfr-validation ]; then
    if [ ! -f "${JFR_SHELL_LAUNCHER}" ]; then
        log_warn "jfr-shell launcher not found at ${JFR_SHELL_LAUNCHER}"
        log_warn "JFR validation will be skipped"
        echo "jfr-shell launcher missing: ${JFR_SHELL_LAUNCHER}" > /tmp/skip-jfr-validation
    elif command -v jbang &> /dev/null; then
        log_info "Pre-warming jfr-shell..."
        if [ -n "${MAVEN_REPOSITORY_PROXY:-}" ]; then
            JBANG_REPOS_OPT="--repos=central=${MAVEN_REPOSITORY_PROXY}"
        else
            JBANG_REPOS_OPT=""
        fi
        if PREWARM_OUT=$(env -u JAVA_HOME jbang --java 25 ${JBANG_REPOS_OPT} "${JFR_SHELL_LAUNCHER}" script /dev/null 2>&1); then
            log_info "jfr-shell ready"
        else
            log_warn "jfr-shell failed to start (io.btrace:jafar-shell not resolvable from Maven)"
            log_warn "JFR validation will be skipped"
            echo "jfr-shell failed to start (io.btrace:jafar-shell not resolvable from Maven)" > /tmp/skip-jfr-validation
            echo "$PREWARM_OUT" | tail -20
        fi
    fi
fi

# ========================================
# 2. Verify Java is available
# ========================================
if [ -z "${JAVA_HOME:-}" ]; then
    if command -v java &> /dev/null; then
        log_info "Java found in PATH"
        java -version 2>&1 | head -3 || true
    else
        echo "ERROR: Java not found. Please set JAVA_HOME or ensure java is in PATH"
        exit 1
    fi
else
    if [ ! -x "${JAVA_HOME}/bin/java" ]; then
        echo "ERROR: Java not found at: ${JAVA_HOME}/bin/java"
        exit 1
    fi

    log_info "Java found at JAVA_HOME: ${JAVA_HOME}"
    "${JAVA_HOME}/bin/java" -version 2>&1 | head -3 || true
fi

# ========================================
# 3. Install basic tools (if needed)
# ========================================
# Check for javac (needed to compile test app)
if [ -n "${JAVA_HOME:-}" ]; then
    if [ ! -x "${JAVA_HOME}/bin/javac" ]; then
        log_warn "javac not found at ${JAVA_HOME}/bin/javac"
        log_warn "This may cause test app compilation to fail"
    fi
elif ! command -v javac &> /dev/null; then
    log_warn "javac not found in PATH"
    log_warn "This may cause test app compilation to fail"
fi

# ========================================
# 4. Create output directories
# ========================================
log_info "Creating output directories..."

mkdir -p integration-test-results
mkdir -p /tmp/jfr-validation

log_info "✓ Prerequisites installation complete"
log_info ""
log_info "Installed tools:"
log_info "  - jbang: $(command -v jbang || echo 'not in PATH')"
log_info "  - jbang JDKs: $(env -u JAVA_HOME jbang jdk list 2>&1 | grep -v '^$' | tr '\n' ' ')"
log_info "  - java: $(command -v java || echo 'not in PATH')"
log_info "  - javac: $(command -v javac || echo 'not in PATH')"
log_info ""
