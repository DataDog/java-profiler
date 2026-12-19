---
name: test-coverage
description: Measure C++ and Java test coverage of origin/main on the host's native CPU architecture (glibc and musl, no emulation) with the oldest and newest JDK of each of OpenJ9, GraalVM and HotSpot, one worktree and subagent per libc, then merge everything into one report. Use when asked for full, merged or cross-platform coverage.
---

# Test coverage across Linux platforms

The run is deliberately small, to keep it fast: only the host's native architecture
(no QEMU or Rosetta emulation), both libcs, the oldest and newest JDK of each of
OpenJ9, GraalVM and HotSpot. Coverage of the other
architecture and the in-between versions is not measured; say so in the report.

Each cell runs `:ddprof-lib:coverageReport -PenableCoverage` in a container through
`utils/run-containers-tests.sh --coverage-out`; `utils/merge-coverage.sh` merges the
cells. Read [doc/building/CodeCoverage.md](../../../doc/building/CodeCoverage.md)
first: the C++ numbers cover the `-O0 -DDEBUG` build only. macOS is not part of the
matrix. Optional arguments: `ref=<git ref>` (default `origin/main`) and
`tests=<pattern>` (passed as `--tests`, for a quick smoke run).

## 1. Preflight

Stop and report on the first failure:
- A container runtime answers: `podman info`, else `docker info`. Use it as `RT` for
  every cell. Docker on macOS needs `colima start` first. Podman's `run` and `build`
  fail outside the CI network (the `ddtool` credential helper times out), and Docker
  Desktop may demand a sign-in that `docker info` does not show: test with `RT ps`
  and `RT run --rm <image> true`, not `info`. With colima, `docker` still points at
  Docker Desktop: run every docker command, the cells included, as
  `DOCKER_CONTEXT=colima` (set it with `export DOCKER_CONTEXT=colima && ` in front of
  a cell's `cd`; do not change the user's default context). Start colima with at
  least `--memory 16`.
- The host has `java`, `python3` and `curl` on `PATH`, and a gcovr at least as new as the one in the base
  images (checked below): an older gcovr rejects the cells' tracefiles ("Wrong format
  version"). If the host's is older or missing, do not change the user's Python;
  after step 2 create `python3 -m venv "$RUN/tools/venv"`, install
  `gcovr==<base image version>` into it, and put `$RUN/tools/venv/bin` first on `PATH`
  in step 4. Both are needed only for step 4, but check now.
- Subagents cannot answer permission prompts. The agents need Bash allow rules for
  `cd * && nohup bash -c './utils/run-containers-tests.sh*` (with colima also the form
  that starts with `export DOCKER_CONTEXT=colima && `) and
  `mv -f */build/test-coverage/*` (for example in `.claude/settings.local.json`). If
  they are missing, tell the user before launching: otherwise every agent is denied
  and reports nothing run.
- Free disk: about 3 GB per worktree plus the container images.
- Memory: `RT info --format '{{.Host.MemTotal}}'` (podman) or `'{{.MemTotal}}'`
  (docker), in bytes. Gradle, the `-O0` compile and the test JVMs of one cell need
  about 8 GB; with less, the Gradle daemon is killed ("Gradle build daemon
  disappeared unexpectedly"). Set `SLOTS` = memory / 8 GB, at most 4. If it is 0,
  stop and ask the user to give the VM more memory (`podman machine set --memory`,
  `colima start --memory`).
- Other containers: list `RT ps`. Running containers share that memory; ask the
  user before stopping any.
- Base images: for each `java-profiler-base:<libc>-<ARCH>` that exists (`ARCH` as in step 2), run
  `RT run --rm --platform linux/<amd64|arm64> <image> gcovr --version`; note the
  newest version for the host check above. If it fails, that agent's first cell must
  pass `--rebuild-base`; the script then rebuilds the JDK images on top of it.

Tell the user the slot count and that a native cell takes 10 to 20 minutes (first
run on a new runtime: more, it builds the images) before starting. The 7 aarch64
cells took about an hour with 2 slots.

## 2. Worktrees

```bash
git fetch origin   # <ref> may be any branch; a stale remote-tracking ref would measure an old commit
COMMIT=$(git rev-parse <ref>)
RUN=$(pwd)/build/test-coverage/$(git rev-parse --short=12 $COMMIT)-$(date -u +%Y%m%dT%H%M%SZ)
case "$(uname -m)" in
  x86_64|amd64) ARCH=x64 ;;
  arm64|aarch64) ARCH=aarch64 ;;
  *) echo "Unsupported host arch" >&2; exit 1 ;;
esac   # on macOS the container VM runs the same architecture as the host
for c in glibc-$ARCH musl-$ARCH; do
  git worktree add --detach "$RUN/wt-$c" $COMMIT
done
```

On macOS, check that `RUN` starts with `$HOME/` and stop if it does not: colima and
podman machine share `$HOME` with their VM by default, and a cell directory the VM
cannot see makes every cell `blocked`.
Check that the worktree's `utils/run-containers-tests.sh` accepts `--coverage-out`
(`grep -q -- --coverage-out`); if it does not, the ref predates coverage mode — stop.

## 3. Subagents

Run at most `SLOTS` subagents at a time, in the background (general-purpose): launch
the first `SLOTS` in one message, and launch the next one when an agent sends its
final per-cell report (interim "waiting" notifications do not free a slot). With
fewer slots than libcs, or uneven cell counts, give a free agent the leftover cells of
the other libc: a cell takes its libc from `--libc`, not from its worktree's name.

Cells per agent: the oldest and newest JDK of each of HotSpot (`8`, `25`), OpenJ9
(`8-j9`, `17-j9`) and GraalVM (`17-graal`, `25-graal`) that CI tests on that platform
(`test_workflow.yml` matrices; musl has neither OpenJ9 nor GraalVM). Skipped on
purpose: the in-between versions (HotSpot 11, 17, 21; `11-j9`; `21-graal`) and CI's
`8-orcl` and `8-ibm`, which have no container image. Keep this table in sync when the
CI matrices change: when the oldest or newest JDK of a family changes, update it.

| Agent | JDKs |
|---|---|
| glibc-x64 | 8 25 8-j9 17-j9 17-graal 25-graal |
| glibc-aarch64 | 17 25 8-j9 17-j9 17-graal 25-graal |
| musl-`<ARCH>` | 8 25 |

glibc-aarch64 has no HotSpot `8`: CI skips HotSpot 8 and 11 there, and
`run-containers-tests.sh` exits 1 with "matrix has no runnable cells". Never list a
JDK the script skips.

Give each agent this brief, filled in:

> Run java-profiler coverage cells for libc=`<libc>`, arch=`<ARCH>`, one at a time,
> in worktree `<RUN>/wt-<libc>-<ARCH>`. JDKs, in order: `<list>`. Runtime: `<RT>`.
> For each JDK `<jdk>`, let `<cell>` be `<RUN>/cells/<libc>-<ARCH>-<jdk>` and `<log>`
> be `<RUN>/logs/<libc>-<ARCH>-<jdk>.log` (absolute paths; `mkdir -p <RUN>/logs`).
> Run `mkdir -p <RUN>/cells` once. Before every retry, move aside any earlier
> `<cell>.exit` and `<cell>.status` with `mv -f <file> <file>.old` (the project denies
> `rm`; skip the move when the file does not exist) so the wait below
> cannot end on an earlier attempt's result. Do not delete `<cell>`: the script clears
> an earlier attempt's export itself. Start the cell detached so no tool
> timeout kills it:
> `cd <wt> && nohup bash -c './utils/run-containers-tests.sh --container=<RT>
> --libc=<libc> --arch=<ARCH> --jdk=<jdk> --test-max-heap=2g --coverage-out=<cell> [--tests=<pattern>];
> echo $? > <cell>.exit' > <log> 2>&1 &`.
> (`--test-max-heap=2g` is needed on every cell: under the `-O0` JaCoCo build the
> default 512m test heap makes the JFR parser of `ContextWallClockTest` run out of
> memory, and the cell fails.)
> Then wait until `<cell>.exit` exists (Monitor with an until-loop, re-armed if it
> times out). Do not end your turn and do not send interim reports while a cell runs:
> send the final report only when every cell has a `.status` file. Do not start the
> next cell before the current one finishes.
> Classify each cell from the exit code, `<cell>/cell.properties` and the log:
> `passed` (exit 0); `failed` (a task failed on its own terms: compile error, test
> failures, gtest failure — name the task and tests); `blocked` (no
> `cell.properties`: image build, download or container failure; or Gradle was
> killed: "Gradle build daemon disappeared unexpectedly", exit 137, `Killed`; or exit
> 70: the export to `<cell>` failed). If
> the log says a coverage tool is missing (`checkCoverageTools`), the cached base
> image predates it: rerun that cell once with `--rebuild-base`. Retry any other
> `blocked` cell once. Do not edit code, change tests or retry `failed` cells. Never
> print more than 30 log lines. Never put the word "gradlew" in a shell command, not
> even in a grep pattern: a hook blocks it — search logs for `What went wrong` or
> `FAILED` instead.
> After a cell's last attempt, write its status (`passed`, `failed` or `blocked`) to
> `<cell>.status`. Report one line per cell: jdk, status, gradle_exit, failing
> task/tests or the blocking error, log path.

While they run, answer the user from their notifications only; if asked for
progress, list which `$RUN/cells/*.exit` files exist.

## 4. Merge

After both agents send their final reports, merge the cells they reported
`passed` or `failed`. Leave out `blocked` cells: a killed Gradle still exports partial
data with `cell.properties`. `merge-coverage.sh` also leaves out any cell whose
`gradle_exit` is 128 or more. A `failed` cell still holds the Java coverage of the tests that ran,
but a failed gtest stops the build before the C++ report, so such a cell has no C++
tracefile. `summary.md` marks, per cell, whether it is in each report.

Before merging, repeat step 1's gcovr version check on all resulting base images,
including images created or rebuilt during step 3. Compare the newest version with
`gcovr --version` on the host. If the host is older or missing, create or update
`$RUN/tools/venv` with `gcovr==<newest base image version>` and put
`$RUN/tools/venv/bin` first on `PATH` for the merge.

```bash
WT=$(ls -d "$RUN"/wt-* | head -1)   # any of the run's worktrees
cells=()
while IFS= read -r s; do
    case "$(cat "$s")" in
        passed|failed) cells+=("${s%.status}") ;;
        blocked) ;;
        *) echo "Unknown status in $s" >&2 ;;
    esac
done < <(find "$RUN/cells" -maxdepth 1 -name '*.status' | sort)
"$WT/utils/merge-coverage.sh" --source-root="$WT" --out="$RUN/merged" "${cells[@]}"
```

Every cell must have a `.status` file holding exactly `passed`, `failed` or `blocked`.
Before merging, fix any cell the loop warns about or that has a `.exit` file but no
`.status` file.

Exit 2 means gcovr failed and the C++ report is incomplete or missing. The Java report
and `summary.md` are still written, and the C++ column of `summary.md` gives the reason
per cell. Report the gcovr errors from stderr. When gcovr rejected every tracefile, the
host gcovr is the likely cause: recheck its version.

## 5. Report

- The commit, the architecture measured, and a per-cell table: libc, arch, jdk, `passed`/`failed`/`blocked`,
  failing tests or blocking error.
- The merged totals from `$RUN/merged/summary.md`, and paths to
  `merged/cpp/index.html` and `merged/java/html/index.html`.
- Which cells are missing from the merge (`blocked` cells) or from one of its reports
  (the C++ and Java columns of `summary.md`) and why, and that every `failed` or missing cell
  lowers the numbers. Say so when `tests=` filtered the run. The C++ report is the
  debug build only.

Leave `$RUN` in place. Offer to remove the worktrees
(`git worktree remove "$RUN"/wt-*`); `cells/`, `logs/` and `merged/` stay until the
user deletes them. On Linux with rootful Docker the container writes `cells/` as
root; remove them with `sudo` or from a container.
