#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export TRACE="$work/trace"

cat >"$work/stub" <<'STUB'
#!/usr/bin/env bash
set -euo pipefail
case ${0##*/} in
    apt-get)
        case $1 in
            update)
                echo update >> "$TRACE"
                [[ ${FAIL_UPDATE:-false} != true ]]
                ;;
            install)
                [[ $DEBIAN_FRONTEND == noninteractive ]]
                [[ $2 == -y ]]
                shift 2
                printf 'package %s\n' "$@" >> "$TRACE"
                ;;
            *) exit 80 ;;
        esac
        ;;
    rm)
        [[ $* == '-rf /var/lib/apt/lists/'* ]]
        echo clean >> "$TRACE"
        ;;
    mkdir|wget)
        printf '%s %s\n' "${0##*/}" "$*" >> "$TRACE"
        ;;
esac
STUB
chmod +x "$work/stub"
for tool in apt-get rm mkdir wget; do
    ln -s stub "$work/$tool"
done

setup="$here/../docker/setup.sh"
PATH="$work:$PATH" bash "$setup" 2>"$work/setup.log"
diff -u - "$TRACE" <<'EXPECTED'
update
package wget
package curl
package zip
package unzip
package time
package maven
package jq
package git
package build-essential
package libjemalloc-dev
package libstdc++6
package libtcmalloc-minimal4
package python3-numpy
package python3-matplotlib
clean
mkdir -p /var/lib/benchmarks
wget -q -O /var/lib/benchmarks/renaissance.jar https://github.com/renaissance-benchmarks/renaissance/releases/download/v0.15.0/renaissance-mit-0.15.0.jar
wget -q -O /var/lib/dacapo.jar https://netix.dl.sourceforge.net/project/dacapobench/9.12-bach-MR1/dacapo-9.12-MR1-bach.jar
EXPECTED

: > "$TRACE"
if PATH="$work:$PATH" FAIL_UPDATE=true bash "$setup" 2>"$work/failure.log"; then
    echo 'The runner setup must stop if apt-get update fails.' >&2
    exit 1
fi
[[ $(<"$TRACE") == update ]]
echo 'runner_setup_test.sh: 2 scenarios passed'
