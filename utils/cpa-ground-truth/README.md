<!-- Copyright 2026, Datadog, Inc. -->
# CPA ground-truth harness

Runs small applications whose critical path is known (each task records its own start and end), under a
dd-trace-java agent with CPA on, and compares what the profiler wrote with that truth. One script builds the
apps, runs a chosen set of scenarios against an agent jar and prints the check table.

## Run it

```bash
utils/cpa-ground-truth/run.sh \
  --agent /path/to/dd-java-agent.jar \
  --analyzer /path/to/cpa-analyzer.jar \
  --jdk /path/to/jdk27 \
  --scenarios S1,S2,S3,S4 --warmup 15 --measure 60
```

Needs bash, python3, curl and a JDK 21+ (the JDK that runs the apps; `--analyzer-jdk` picks another one for the
build and the analyzer). The apps are built with `--release 21`, so any JDK from 21 on can run them. `--list`
shows the scenarios, `--dry-run` prints the inputs and the plan without building. `--agent-sha256` and
`--analyzer-sha256` stop the run when the jar is not the one you meant to test.

- **Agent jar:** a dd-java-agent built from the CPA branch under test, with the ddprof jar of the same change
  (`-Pddprof.jar=...` when building dd-trace-java).
- **Analyzer jar:** the standalone CPA analyzer (`report` command, plus the decoder that `GtCheck` and the
  other Java checks load). It is not in this repository, so you pass the file; the run prints its sha256.
- **Backend runner (S9):** the offline runner of the shipped backend analysis (`cpa-backend-runner`, built from the
  profiling backend). S9 runs take their `report.json` from it (`--backend-runner`, `--runner-jdk`, anchors kept 600 s);
  `GtCheck`/`H2Check` still decode the recording with the analyzer jar. `--s9-analyzer standalone` scores S9 with
  the jar instead, to compare the two; `tools/s9-report.sh <runDir> backend|standalone` redoes the report of one
  recorded run.
- **Third-party jars** (OpenTelemetry API, dd-trace-api, grpc-java, Netty) are not in git: `deps.txt` pins each
  Maven Central path with its sha256, `fetch-deps.sh` downloads them into `build/lib` and refuses any other
  bytes. `MAVEN_BASE` points it at a mirror.

## Scenarios

| Scenario | Runs as | What it models |
|---|---|---|
| S1-S4 | `plat` | futures on platform-thread pools: S1 `allOf` of three branches then a stage; S2 four jobs on a one-thread pool (queue wait); S3 `anyOf` of a fast and a slow branch; S4 the root blocks in `allOf(...).join()`, then a tail |
| S5, S6, S8 | `vt` | the same shapes on virtual threads (S6 through `Future.get`, S8 with a root tail) |
| S7 | `s7` | virtual threads on a two-carrier scheduler (set by the harness) |
| S9 | `s9` | request shape of a Micronaut/Netty service: query fan-out, response flow, span finished by a flush listener |
| S10 | `s10` | real grpc-java client and server in one JVM |
| S11 | `s11` | plain Netty 4.1 HTTP client and server in one JVM |
| S12, S12T | `s12`, `s12t` | one heavy request past the child cap and the event budget; S12T pins the budget to 2000, turns the extra budget off and expects a flagged truncation |
| S12R | `s12r` | a remote fan-out past the child cap, then local CPU |
| S13, S13V | `s13` | a reader parked on a queue another task feeds (platform and virtual threads); runs with `profiling.cpa.park.edges=true` |

S9 is the known-limitation scenario: its span finishes in a flush listener on a thread with no CPA task, so no edge
into the root exists and 5 of its 8 checks fail with the current agent (3 pass: harness validity, budget, no self-edges).
Read it as a map of that limitation, not as a gate; S1-S4 is the default set.

Scenarios that share a run are the ones whose checks were built for one JVM; the sources carry the details
(`src/*/gt/*.java`, the Javadoc of each scenario). `GT_EXTRA` adds JVM flags to every run, for example
`-Ddd.profiling.cpa.budget=2000`. `CPA_BUDGET` (default 5000, the agent default) is the event budget the S9 check (`H2Check`)
expects; set it to the agent's `profiling.cpa.budget` when that differs.

## Output

`<out>/<run>/` holds, per run: `truth.jsonl`, `jfr/`, `agent.log`, `app-stdout.log`, the analyzer's `report.json`,
the check files (`verify*.txt`) and `counters.txt` (the profiler counters; `cpa_logical_events_dropped` must be 0).
`<out>/check-table.txt` is the table the script prints: one row per check with `PASSED`, `FAILED`,
`INCONCLUSIVE` or `BLOCKED`. A run that wrote no check file is `BLOCKED`, never passed; `[INFO]` lines are listed but are not checks.

Exit code: 0 every check passed, 1 a check failed, 2 bad input or a failed build or run, 3 some check is
inconclusive or blocked.

## Tests

`python3 -I -m unittest discover -s utils/cpa-ground-truth/tests` covers the scenario plan, the check table,
the dependency fetch and the argument handling of `run.sh`. The scenarios themselves need an agent and an
analyzer, so they are not part of any CI job.
