#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.

set -euo pipefail

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
SETUP=${1:-"$HERE/../docker/setup.sh"}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
export TRACE="$TMP/trace"

cat > "$TMP/apt" <<'EOF'
#!/bin/bash
printf 'apt %s\n' "$1" >> "$TRACE"
case "$1" in
  update) exit "$UPDATE_STATUS" ;;
  install)
    shift
    noninteractive=false
    toolchain=false
    for arg in "$@"; do
      case "$arg" in
        -y) noninteractive=true ;;
        build-essential) toolchain=true ;;
      esac
    done
    [[ "$noninteractive" == true && "$toolchain" == true ]] || exit 98
    exit "$INSTALL_STATUS"
    ;;
  *) exit 99 ;;
esac
EOF
cat > "$TMP/mkdir" <<'EOF'
#!/bin/bash
printf 'mkdir\n' >> "$TRACE"
EOF
cat > "$TMP/wget" <<'EOF'
#!/bin/bash
printf 'wget\n' >> "$TRACE"
EOF
chmod +x "$TMP/apt" "$TMP/mkdir" "$TMP/wget"

check() {
  local code=$1 calls=$2 rc=0
  : > "$TRACE"
  PATH="$TMP" "$BASH" "$SETUP" > "$TMP/output" 2>&1 || rc=$?
  if [[ "$rc" != "$code" || "$(<"$TRACE")" != "$calls" ]]; then
    printf 'update=%s install=%s: expected status %s and calls %q, got %s and %q\n' \
      "$UPDATE_STATUS" "$INSTALL_STATUS" "$code" "$calls" "$rc" "$(<"$TRACE")" >&2
    return 1
  fi
}

UPDATE_STATUS=17 INSTALL_STATUS=0 check 17 'apt update'
UPDATE_STATUS=0 INSTALL_STATUS=18 check 18 $'apt update\napt install'
UPDATE_STATUS=0 INSTALL_STATUS=0 check 0 $'apt update\napt install\nmkdir\nwget\nwget'
printf '%s\n' 'apt install -y "wget build-essential"' > "$TMP/combined-package"
printf '%s\n' 'apt install "-y wget" build-essential' > "$TMP/combined-option"
UPDATE_STATUS=0 INSTALL_STATUS=0 SETUP="$TMP/combined-package" check 98 'apt install'
UPDATE_STATUS=0 INSTALL_STATUS=0 SETUP="$TMP/combined-option" check 98 'apt install'
printf 'runner_setup_test.sh: 5 checks passed\n'
