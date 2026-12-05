#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
# Writes report.html, report.json and analyzer-cli.txt of one S9 run directory, over its measure window.
# Usage: s9-report.sh <runDir> backend|standalone
# env:   AJBIN (java bin dir of the standalone analyzer), ANALYZER (its jar) for "standalone";
#        RUNNER (cpa-backend-runner script), RJBIN (java bin dir of the runner, JDK 21+) for "backend".
# "backend" scores with the shipped backend analysis; its anchors live 600 s so the span the flush listener
# finishes late stays linked to its root. "standalone" is the previous scoring, kept for comparison.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
RUN=$(cd "${1:?run dir}" && pwd)
MODE=${2:?backend|standalone}
cd "$RUN" || exit 2
read -r F TO < <(python3 -I "$HERE/window.py" .)
echo "measure window: --from $F --to $TO" > window.txt
ARGS=(report jfr/*.jfr -o "$RUN/report.html" --json "$RUN/report.json" --max-traces 100000 --from "$F" --to "$TO")
case $MODE in
  standalone)
    : "${AJBIN:?set AJBIN}" "${ANALYZER:?set ANALYZER}"
    echo "java -jar cpa-analyzer.jar ${ARGS[*]}" > analyzer-cmd.txt
    "$AJBIN/java" -jar "$ANALYZER" "${ARGS[@]}" > analyzer-cli.txt 2>&1 ;;
  backend)
    : "${RJBIN:?set RJBIN}" "${RUNNER:?set RUNNER}"
    ARGS+=(--anchor-ttl-seconds 600)
    echo "cpa-backend-runner ${ARGS[*]}" > analyzer-cmd.txt
    JAVA="$RJBIN/java" "$RUNNER" "${ARGS[@]}" > analyzer-cli.txt 2>&1 ;;
  *) echo "s9-report.sh: unknown mode $MODE (backend or standalone)" >&2; exit 2 ;;
esac
