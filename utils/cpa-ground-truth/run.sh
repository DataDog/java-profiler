#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
# Builds the CPA ground-truth apps, runs the chosen scenarios against an agent jar and prints the check table.
# See README.md. Usage:
#   run.sh --agent <dd-java-agent.jar> --analyzer <cpa-analyzer.jar> --jdk <java home> [options]
# Options: --scenarios S1,S2,... (default S1,S2,S3,S4)  --warmup SEC (15)  --measure SEC (60)
#          --out DIR (default <work>/out/<timestamp>)  --work DIR (default <here>/build)
#          --analyzer-jdk <java home> (JDK 21+ for the analyzer and the build; default --jdk)
#          --backend-runner <cpa-backend-runner> (the shipped backend analysis; scores S9, see --s9-analyzer)
#          --runner-jdk <java home> (JDK 21+ for the backend runner; default --analyzer-jdk)
#          --s9-analyzer backend|standalone (default backend: the S9 report comes from --backend-runner;
#            standalone: from --analyzer, the previous scoring, for comparison)
#          --agent-sha256 HEX / --analyzer-sha256 HEX / --runner-sha256 HEX (fail when the file differs; the runner
#            hash covers the launcher script, not its lib/ jars)  --dry-run  --build-only  --list
# env: GT_EXTRA (JVM flags for every run), CPA_BUDGET (budget H2Check expects, default 5000, the agent default), MAVEN_BASE.
# Exit code: 0 all checks passed, 1 a check failed, 2 bad input or a failed build or run, 3 some check is
# inconclusive or blocked.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
AGENT=""; ANALYZER=""; JDK=""; AJDK=""; SCEN="S1,S2,S3,S4"; WARM=15; MEAS=60; OUT=""; WORK="$HERE/build"
AGENT_SHA=""; ANALYZER_SHA=""; DRY=0; BUILD_ONLY=0
RUNNER=""; RJDK=""; RUNNER_SHA=""; S9_ANALYZER=backend

die() { echo "run.sh: $*" >&2; exit 2; }
sha256() { if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -d' ' -f1; else shasum -a 256 "$1" | cut -d' ' -f1; fi; }

while [ $# -gt 0 ]; do
  case $1 in
    --agent) AGENT=${2:?}; shift 2 ;;
    --analyzer) ANALYZER=${2:?}; shift 2 ;;
    --jdk) JDK=${2:?}; shift 2 ;;
    --analyzer-jdk) AJDK=${2:?}; shift 2 ;;
    --backend-runner) RUNNER=${2:?}; shift 2 ;;
    --runner-jdk) RJDK=${2:?}; shift 2 ;;
    --runner-sha256) RUNNER_SHA=${2:?}; shift 2 ;;
    --s9-analyzer) S9_ANALYZER=${2:?}; shift 2 ;;
    --scenarios) SCEN=${2:?}; shift 2 ;;
    --warmup) WARM=${2:?}; shift 2 ;;
    --measure) MEAS=${2:?}; shift 2 ;;
    --out) OUT=${2:?}; shift 2 ;;
    --work) WORK=${2:?}; shift 2 ;;
    --agent-sha256) AGENT_SHA=${2:?}; shift 2 ;;
    --analyzer-sha256) ANALYZER_SHA=${2:?}; shift 2 ;;
    --dry-run) DRY=1; shift ;;
    --build-only) BUILD_ONLY=1; shift ;;
    --list) exec python3 -I "$HERE/plan.py" --list ;;
    -h|--help) sed -n 2,14p "$0"; exit 0 ;;
    *) die "unknown option $1" ;;
  esac
done

PLAN=$(python3 -I "$HERE/plan.py" "$SCEN") || exit 2
[ -f "$AGENT" ] || die "--agent: no such file: $AGENT"
[ -f "$ANALYZER" ] || die "--analyzer: no such file: $ANALYZER"
[ -x "$JDK/bin/java" ] || die "--jdk: no $JDK/bin/java"
AJDK=${AJDK:-$JDK}
case $S9_ANALYZER in backend|standalone) ;; *) die "--s9-analyzer: $S9_ANALYZER is not backend or standalone" ;; esac
USE_RUNNER=0
if [ "$S9_ANALYZER" = backend ] && echo "$PLAN" | cut -d'|' -f2 | grep -q 'S9'; then USE_RUNNER=1; fi
RJDK=${RJDK:-$AJDK}
if [ "$USE_RUNNER" = 1 ]; then
  [ -f "$RUNNER" ] || die "--backend-runner: no such file: $RUNNER (S9 is scored with it; --s9-analyzer standalone keeps --analyzer)"
  [ -x "$RJDK/bin/java" ] || die "--runner-jdk: no $RJDK/bin/java"
fi
[ -x "$AJDK/bin/javac" ] || die "--analyzer-jdk: no $AJDK/bin/javac (a JDK 21+ is needed to build)"
AGENT=$(cd "$(dirname "$AGENT")" && pwd)/$(basename "$AGENT"); ANALYZER=$(cd "$(dirname "$ANALYZER")" && pwd)/$(basename "$ANALYZER")
AGENT_HASH=$(sha256 "$AGENT"); ANALYZER_HASH=$(sha256 "$ANALYZER")
if [ "$USE_RUNNER" = 1 ]; then
  RUNNER=$(cd "$(dirname "$RUNNER")" && pwd)/$(basename "$RUNNER"); RUNNER_HASH=$(sha256 "$RUNNER")
  [ -z "$RUNNER_SHA" ] || [ "$RUNNER_SHA" = "$RUNNER_HASH" ] || die "runner sha256 is $RUNNER_HASH, expected $RUNNER_SHA"
fi
[ -z "$AGENT_SHA" ] || [ "$AGENT_SHA" = "$AGENT_HASH" ] || die "agent sha256 is $AGENT_HASH, expected $AGENT_SHA"
[ -z "$ANALYZER_SHA" ] || [ "$ANALYZER_SHA" = "$ANALYZER_HASH" ] || die "analyzer sha256 is $ANALYZER_HASH, expected $ANALYZER_SHA"
OUT=${OUT:-$WORK/out/$(date +%Y%m%d-%H%M%S)}
[ ! -e "$OUT" ] || die "out dir exists: $OUT"
AJBIN=$AJDK/bin; JBIN=$JDK/bin

echo "agent    $AGENT"
echo "         sha256 $AGENT_HASH"
echo "analyzer $ANALYZER"
echo "         sha256 $ANALYZER_HASH"
if [ "$USE_RUNNER" = 1 ]; then
  echo "S9 scored by the backend runner $RUNNER"
  echo "         sha256 $RUNNER_HASH   jdk: $("$RJDK/bin/java" -version 2>&1 | head -1)"
else
  echo "S9 scored by the standalone analyzer (--s9-analyzer $S9_ANALYZER)"
fi
echo "jdk      $("$JBIN/java" -version 2>&1 | head -1)   build/analysis jdk: $("$AJBIN/java" -version 2>&1 | head -1)"
echo "runs     $(echo "$PLAN" | cut -d'|' -f1,2 | tr '|\n' ': ')   warmup ${WARM}s measure ${MEAS}s"
if [ "$DRY" = 1 ]; then echo "$PLAN"; exit 0; fi

# --- build: pinned third-party jars, then the app classes (release 21: they run on every JDK from 21 on)
groups=" "
while IFS='|' read -r run scen main libs opts analysis arg; do
  case $main in
    gt.GroundTruth) groups+="core " ;;
    gt.GroundTruthGrpc) groups+="core grpc " ;;
    gt.GroundTruthNetty) groups+="core netty " ;;
    gt.GroundTruthTrunc|gt.GroundTruthRemote) groups+="core grpc trunc " ;;
  esac
done <<< "$PLAN"
build_group() { # <group> <classpath of the sources>
  local g=$1 cp=$2
  case $g in core|grpc|netty) bash "$HERE/fetch-deps.sh" "$g" "$WORK/lib/$g" || die "could not fetch the $g jars" ;; esac
  mkdir -p "$WORK/bin/$g"
  "$AJBIN/javac" --release 21 -nowarn -cp "$cp" -d "$WORK/bin/$g" "$HERE"/src/$g/gt/*.java || die "build of $g failed"
}
L=$WORK/lib; B=$WORK/bin
for g in core grpc netty trunc; do
  [[ $groups == *" $g "* ]] || continue
  case $g in
    core) build_group core "$L/core/*" ;;
    grpc) build_group grpc "$B/core:$L/core/*:$L/grpc/*" ;;
    netty) build_group netty "$B/core:$L/core/*:$L/netty/*" ;;
    trunc) build_group trunc "$B/core:$B/grpc:$L/core/*:$L/grpc/*" ;;
  esac
done

if [ "$BUILD_ONLY" = 1 ]; then echo "built the apps of: $(echo "$PLAN" | cut -d'|' -f1 | tr '\n' ' ')in $WORK"; exit 0; fi

# --- one run: the app under the agent, then the analyzer and the checks of its scenarios
run_app() { # <run> <main> <libs> <opts> <scenario arg>
  local run=$1 main=$2 libs=$3 opts=$4 arg=$5 cp="" g d
  d=$OUT/$run
  for g in ${libs//,/ }; do cp+="${cp:+:}$B/$g:$L/$g/*"; done
  case $main in gt.GroundTruthTrunc|gt.GroundTruthRemote) cp+=":$B/trunc" ;; esac
  mkdir -p "$d/jfr"
  "$JBIN/java" -version > "$d/java-version.txt" 2>&1
  local extra=($opts ${GT_EXTRA:-})
  "$JBIN/java" ${extra[@]+"${extra[@]}"} \
    -javaagent:"$AGENT" \
    -Ddd.service=cpa-ground-truth -Ddd.env=local \
    -Ddd.trace.otel.enabled=true \
    -Ddd.trace.agent.url=http://127.0.0.1:9 \
    -Ddd.profiling.enabled=true -Ddd.profiling.ddprof.enabled=true \
    -Ddd.profiling.cpa.enabled=true -Ddd.profiling.cpa.sample.rate=1.0 \
    -Ddd.profiling.debug.dump_path="$d/jfr" \
    -Ddd.profiling.upload.period=10 -Ddd.profiling.start-delay=0 \
    -Ddd.profiling.ddprof.cpu.interval.ms=10 -Ddd.profiling.ddprof.wall.interval.ms=10 \
    -Ddatadog.slf4j.simpleLogger.log.com.datadog.profiling.ddprof=debug \
    -Ddatadog.slf4j.simpleLogger.log.datadog.trace.core.CoreTracer=debug \
    -Ddatadog.slf4j.simpleLogger.log.com.datadog.profiling.agent=debug \
    -Dgt.tailSleepMs=25000 \
    -cp "$cp" "$main" "$d" "$WARM" "$MEAS" ${arg:+"$arg"} > "$d/app-stdout.log" 2> "$d/agent.log"
  echo "exit=$?" > "$d/exit.txt"
  { echo "agent $AGENT"; echo "sha256 $AGENT_HASH"; echo "analyzer sha256 $ANALYZER_HASH"; echo "jdk $JDK"
    echo "main $main $arg"; echo "java opts ${opts:-none} ${GT_EXTRA:-}"; echo "warmup $WARM measure $MEAS"
    echo "host $(uname -sm) cpus $(getconf _NPROCESSORS_ONLN)"; } > "$d/agent.txt"
  cat "$d/exit.txt"
}

analyze_run() { # <run> <analysis> <scenarios>   writes the verify*.txt files; prints the failed steps
  local run=$1 analysis=$2 scen=$3 d
  d=$OUT/$run
  ( cd "$d" || exit 1
    local F TO
    read -r F TO < <(python3 -I "$HERE/tools/window.py" .)
    echo "measure window: --from $F --to $TO" > window.txt
    if [ "$USE_RUNNER" = 1 ] && [[ ",$scen," == *,S9,* ]]; then
      # only the report of S9 comes from the backend runner; GtCheck/H2Check below keep decoding with the jar
      RJBIN=$RJDK/bin RUNNER=$RUNNER bash "$HERE/tools/s9-report.sh" "$d" backend || echo "analyzer rc=$?"
    else
      "$AJBIN/java" -jar "$ANALYZER" report jfr/*.jfr -o "$d/report.html" --json "$d/report.json" \
        --max-traces 100000 --from "$F" --to "$TO" > analyzer-cli.txt 2>&1 || echo "analyzer rc=$?"
    fi
    gt_check() { "$AJBIN/java" -cp "$ANALYZER" "$HERE/check/GtCheck.java" "$d" measure > gtcheck-stdout.txt 2>&1 || echo "GtCheck rc=$?"; }
    case $analysis in
      std|std+grpc)
        gt_check
        case ",$scen," in *,S9,*)
          "$AJBIN/java" -cp "$ANALYZER" "$HERE/check/H2Check.java" "$d" "${CPA_BUDGET:-5000}" > h2check-stdout.txt 2>&1 || echo "H2Check rc=$?" ;;
        esac
        python3 -I "$HERE/check/verify_v2.py" "$d" > verify-stdout.txt 2>&1 || echo "verify_v2 rc=$?"
        [ "$analysis" = std+grpc ] && { python3 -I "$HERE/check/verify_grpc.py" "$d" > verify-grpc-stdout.txt 2>&1 || echo "verify_grpc rc=$?"; } ;;
      s13)
        gt_check
        python3 -I "$HERE/check/verify_s13.py" "$d" > verify-s13-stdout.txt 2>&1 || echo "verify_s13 rc=$?" ;;
      netty)
        python3 -I "$HERE/check/verify_netty.py" "$d" > verify-netty-stdout.txt 2>&1 || echo "verify_netty rc=$?" ;;
      trunc-complete|trunc-truncated)
        "$AJBIN/java" -cp "$ANALYZER" "$HERE/tools/TruncDump.java" $(ls -tr jfr/*.jfr) > trunc-dump.txt 2> trunc-dump-stderr.txt || echo "TruncDump rc=$?"
        python3 -I "$HERE/check/verify_trunc.py" "$d" "${analysis#trunc-}" > verify-trunc.txt 2>&1 || echo "verify_trunc rc=$?" ;;
      s12r)
        "$AJBIN/java" -cp "$ANALYZER" "$HERE/tools/SumDump.java" $(ls -tr jfr/*.jfr) > sum-dump.txt 2> sum-dump-stderr.txt || echo "SumDump rc=$?"
        python3 -I "$HERE/check/verify_s12r.py" "$d" > verify-s12r.txt 2>&1 || echo "verify_s12r rc=$?" ;;
    esac
    "$AJBIN/java" -cp "$ANALYZER" "$HERE/tools/Counters.java" $(ls -tr jfr/*.jfr) > counters.txt 2> counters-stderr.txt || echo "Counters rc=$?"
  )
}

specs=()
status=0
while IFS='|' read -r run scen main libs opts analysis arg; do
  echo "$(date +%H:%M:%S) run $run ($scen) -> $OUT/$run"
  run_app "$run" "$main" "$libs" "$opts" "$arg"
  if ! grep -q '^exit=0$' "$OUT/$run/exit.txt"; then
    echo "run.sh: app run $run failed, see $OUT/$run/agent.log and app-stdout.log" >&2
    status=2
  fi
  analyze_run "$run" "$analysis" "$scen"
  case $analysis in
    std) specs+=("$run=verify.txt") ;;
    std+grpc) specs+=("$run=verify.txt,verify-grpc.txt") ;;
    s13) specs+=("$run=verify-s13.txt") ;;
    netty) specs+=("$run=verify-netty.txt") ;;
    trunc-*) specs+=("$run=verify-trunc.txt") ;;
    s12r) specs+=("$run=verify-s12r.txt") ;;
  esac
  grep -h '^cpa_\|^CPA_\|logical' "$OUT/$run/counters.txt" 2>/dev/null | sed "s/^/  counter [$run] /"
done <<< "$PLAN"

echo
python3 -I "$HERE/check_table.py" "$OUT" "${specs[@]}" | tee "$OUT/check-table.txt"
rc=${PIPESTATUS[0]}
echo "results in $OUT"
[ "$status" = 0 ] || exit "$status"
exit "$rc"
