# Utility Scripts

<!-- Copyright 2026, Datadog, Inc -->

This directory contains utility scripts for managing the java-profiler project.

Scripts that produce measurements or gate CI fail loud. A failed run, an exit status above 128 (death by signal), a missing expected output line (e.g. `[metrics]`), or a tool path that cannot be resolved is reported on stderr and makes the script exit non-zero, or marks its report INVALID. Never substitute default values such as `0`, discard a child's stderr, or silently fall back to another tool on `PATH`.

---

## Release

### `release.sh`

Triggers the Validated Release workflow using GitHub CLI to create a new release.

**Prerequisites:**
- [GitHub CLI](https://cli.github.com/) installed and authenticated
- [jq](https://jqlang.github.io/jq/) installed
- Git repository is up to date
- The authenticated user has write, maintain, or admin repository access
- You are on the correct branch for the release type

**Usage:**
```bash
./utils/release.sh <release_type> [options]
```

**Arguments:**
- `release_type`: Type of release (`major`, `minor`, or `patch`)

**Options:**
- `--no-dry-run`: Actually perform the release (default is dry-run)
- `--skip-tests`: Skip pre-release tests (emergency releases only)
- `--branch <name>`: Specify branch to release from (default: current branch)
- `--commit <sha>`: Specify commit SHA to release (default: interactive selection)
- `--help`: Show help message

**Branch rules:**
- **Major/Minor releases**: must be run from `main`
- **Patch releases**: must be run from a `release/X.Y._` branch

**Release flow:**
1. Validates inputs and branch rules
2. Fetches and verifies the selected branch is up to date with
   `origin` (a checked-out local branch that's behind or ahead of origin
   fails fast with pull instructions)
3. For patch releases, asks whether to pick PRs from `main` to backport onto
   the release branch first; if you accept, you select which PRs, a combined
   backport PR is opened, and the script exits so you can merge it and re-run
4. Interactive commit selection (or use `--commit`)
5. Triggers GitHub Actions "Validated Release" workflow
6. Workflow runs pre-release tests, then creates the annotated tag on the
   selected commit (and a release branch for minor/major releases)
7. Tag push triggers GitLab, which publishes the Maven artifacts, and the
   GitHub release workflows attach the release assets

No file modifications or version-bump PRs are needed — the version is
computed from git tags at build time. The next build from `main` (or the
release branch) automatically sees the new tag and computes the next
snapshot version.

Interactive pickers (branch and commit selection) support ↑/↓/Enter, and
can be cancelled at any time with `q` or Ctrl-C.

A dry run never creates a tag, pushes a branch, or triggers GitLab.

If workflow monitoring loses its API connection, the script checks the run's
status and reconnects to the same run, making up to three monitoring attempts
per monitoring window. All attempts share a one-hour deadline. When the deadline
is reached, the script allows up to ten seconds for a final status query, including
when it must retry a query interrupted by the shared deadline. If the result remains
unconfirmed, an interactive session asks whether to watch the same run for another
hour. Answering `y` or `yes` renews the deadline and monitoring attempts. Answering
`n`, pressing Enter, or reaching EOF stops monitoring with
`WORKFLOW STATUS UNKNOWN` and a nonzero exit. Unattended sessions stop without
prompting. The remote workflow keeps running when local monitoring stops.
`RELEASE_MONITOR_TIMEOUT_SECONDS` overrides the default 3600-second deadline.
Check the existing run before starting another release.
Recognized completed outcomes retain GitHub's exact conclusion in the output.
Only a confirmed `success` exits zero; other recognized conclusions exit nonzero.
Only `failure` and `startup_failure` are labelled as workflow failures.

### Testing release automation

`.github/scripts/tests/test_release_automation.sh` is a single hermetic shell
test. It validates release tag/branch creation, version computation,
and recovery from workflow monitoring errors using temporary local Git
repositories and a GitHub CLI fixture. It does not load credentials or contact
GitHub, so it cannot publish, tag, push, or merge anything remotely.
The terminal interaction tests require Python 3.

```bash
.github/scripts/tests/test_release_automation.sh
.github/scripts/tests/test_release_train.sh
.github/scripts/tests/test_file_jira_issue.sh
```

### Automated release train

The nightly certification, the Friday minor release and the dd-trace-java
bump PR run without operator input. See
[doc/building/ReleaseTrain.md](../doc/building/ReleaseTrain.md) for the
workflow contracts, secrets and failure handling. The scripts behind it live
in `.github/scripts/`: `certify.sh` (attach the certification note),
`pick-release-candidate.sh` (select the train candidate),
`file-jira-issue.sh` (PROF ticket filing) and `bump-ddtrace.sh`
(dependency bump PR).

---

## Backport

### `backport-pr.sh`

Cherry-picks a merged PR onto a release branch, pushes the backport branch, and opens a PR.

**Prerequisites:**
- [GitHub CLI](https://cli.github.com/) installed and authenticated
- [jq](https://jqlang.github.io/jq/) installed
- Clean working tree

**Usage:**
```bash
./utils/backport-pr.sh [--dry-run] [<release-name>] <pr-number-or-url>
```

**Arguments:**
- `<release-name>`: Target release branch suffix, e.g. `1.9._` (maps to `release/1.9._`). If omitted, an interactive picker is shown.
- `<pr-number-or-url>`: PR number (`420`) or full GitHub URL.
- `--dry-run`: Preview without making changes.

**Examples:**
```bash
./utils/backport-pr.sh 1.9._ 420
./utils/backport-pr.sh 420          # interactive branch selection
./utils/backport-pr.sh --dry-run 1.9._ 420
```

### `prepare-patch.sh`

Finds PRs merged to `main` since a release branch diverged, lets you
multi-select which ones to backport, cherry-picks them onto a single new
branch off the release branch, runs `./gradlew buildDebug` to catch a
combination that doesn't build before pushing, and opens one combined PR.
Also invoked interactively from `release.sh` when preparing a patch release.

**Prerequisites:**
- [GitHub CLI](https://cli.github.com/) installed and authenticated
- [jq](https://jqlang.github.io/jq/) installed
- Clean working tree

**Usage:**
```bash
./utils/prepare-patch.sh [--branch release/X.Y._] [--no-dry-run]
```

**Options:**
- `--branch <name>`: Release branch to prepare. If omitted, an interactive picker is shown.
- `--no-dry-run`: Actually cherry-pick, push, and open the PR (default is dry-run).

**Examples:**
```bash
./utils/prepare-patch.sh --branch release/1.9._            # dry-run, preview only
./utils/prepare-patch.sh                                   # interactive branch selection, dry-run
./utils/prepare-patch.sh --no-dry-run --branch release/1.9._
```

Test candidate discovery with local Git repositories and a GitHub CLI fixture:

```bash
bash utils/tests/test_prepare_patch.sh
```

---

## Testing

### `run-containers-tests.sh`

Runs tests in containers across various OS/libc/JDK combinations, mirroring the CI matrix locally. Defaults to Podman; on macOS use Docker via colima (`--container=docker`) — podman's credential-helper lookup for the Datadog registries (ddtool) fails outside the CI network and aborts container commands.

**Usage:**
```bash
./utils/run-containers-tests.sh [options]
  --libc=glibc|musl|all[,..]      (default: glibc)
  --jdk=8|11|17|21|25|8-j9|...|17-zing|21-zing|regular|j9|graal|zing|all[,..]
                                    (default: 21)
  --arch=x64|aarch64|all[,..]     (default: auto-detect)
  --config=debug|release|asan|tsan|all[,..] (default: debug)
  --container=podman|docker       (default: podman)
  --tests="TestPattern"           (optional)
  --gtest                         (enable C++ gtests)
  --gtest-task=Task               (run one C++ gtest task)
  --shell                         (drop to shell instead of running tests)
  --mount                         (mount local repo instead of cloning)
  --rebuild                       (force rebuild of container images)
  --matrix                        (preview a full matrix)
  --run                           (execute an inferred matrix without prompting)
  --fail-fast                     (stop matrix execution on first failure)
```

Examples:
```bash
# Run a single C++ gtest binary in ASan mode
./utils/run-containers-tests.sh --config=asan --gtest-task=elfparser_ut

# Use Docker via colima (recommended on macOS)
./utils/run-containers-tests.sh --container=docker --libc=glibc --jdk=21

# Preview selected JDKs across every supported libc/architecture pair
./utils/run-containers-tests.sh --libc=all --jdk=8,17,21 --arch=all

# Run all supported musl cells without an interactive prompt
./utils/run-containers-tests.sh --matrix --libc=musl --run

# Run all OpenJ9 or Zing cells
./utils/run-containers-tests.sh --matrix --jdk=j9 --run
./utils/run-containers-tests.sh --matrix --jdk=zing --run
```

### `install-zing.sh`

Downloads and caches a pinned Azul Prime (Zing) 17 or 21 tarball from Azul's public CDN with SHA-256 verification and bounded retries. Use it on bare Linux glibc hosts and workspaces where SDKMAN! cannot install Zing; `run-containers-tests.sh`, `run-chaos-harness.sh`, and GitLab CI scripts share its pins.

```bash
# Install Zing 21 into the user cache, export JAVA_TEST_HOME, and run a
# focused suite: the full testDebug suite still carries the known PROF-17119
# Zing failures until that fix lands (CI quarantines them).
zing_env="$(./utils/install-zing.sh --version=21 --env)" && eval "$zing_env" && \
  ./.claude/commands/build-and-summarize :ddprof-test:testDebug -Ptests='ContendedCallTraceStorageTest'

# Query the pinned URL or SHA-256 without downloading (works on macOS)
./utils/install-zing.sh --print-url --version=17 --arch=aarch64
```

Single-value commands run one container test configuration immediately. When any dimension expands to multiple cells, the script prints a compact status table first; interactive terminals ask for confirmation, while non-interactive runs require `--run` to execute. Matrix execution prints the status table again after all cells finish and writes summaries to `build/reports/container-matrix/summary.md` and `build/reports/container-matrix/summary.json`. Matrix gtest runs require a short `--gtest-task` name so the task follows each cell's configuration. Cells not run because of `--fail-fast` are reported as cancelled separately from unsupported cells that are skipped.

Clone mode (the default) builds the committed HEAD of the checkout that contains the script. Uncommitted changes are not built. The script clones HEAD into a temporary `build/container-source.*` directory, and the container clones from that copy, so clone mode also works from a git worktree. The script deletes the directory when it exits. A killed run can leave it behind. Before the test run, a short probe container checks that the runtime can see the source directory. On macOS, podman machine and colima share only some host directories with their VM, so a checkout outside them stops with an error. Test containers run with `--pids-limit=-1`, because the stress tests exceed podman's default limit of 2048 processes.

### `check-signal-reachability.py`

Static async-signal-safety check. Builds a call graph from the relocations of the debug object files (`objdump -dr`) and reports every function reachable from a signal handler or malloc hook that calls an unsafe symbol (heap allocation, locks, stdio, dynamic-loader calls, dynamic TLS, logging). The entry points, unsafe symbols and known findings are data lists at the top of the script. ELF objects only (Linux x64/aarch64); needs GNU `objdump` and `c++filt`.

**Usage:**
```bash
./utils/check-signal-reachability.py --obj-dir ddprof-lib/build/obj/main/debug [--allowlist <file>]
./utils/check-signal-reachability.py --self-test   # planted violations in utils/tests/signal-reachability-fixture.cpp
./gradlew :ddprof-lib:checkSignalReachability      # opt-in; SKIPPED when the debug objects are not ELF
```

Exit codes: `0` no findings outside the allowlist (or self-test passed), `1` new findings (one `<object>:<caller> -> <unsafe symbol> (via <path>)` line each), `2` usage/environment error. `--allowlist` replaces the built-in known findings; one entry per line: `<caller>[|<caller>...] -> <unsafe symbol>  # <JIRA-KEY>`.

### Source quality checks

Standalone checks over the checkout. Except for the link checker, the Python checks use only the standard library. Each prints one `<path>[:<line>]: <problem>` line per violation and exits `0` clean, `1` violations, `2` environment error; `--root` selects the checkout (default: the one containing the script).

| Script | Checks |
|---|---|
| `check-jvm-boundary-includes.py` | Shared code in `ddprof-lib/src/main/cpp` does not `#include "hotspot/"`, `"j9/"` or `"zing/"` headers (quoted or angle-bracket form), except the boundary files and the known exceptions (mirrors `doc/architecture/JvmSupportLayer.md#known-boundary-exceptions`). |
| `check-doc-index.py` | Every `doc/**/*.md` is linked from `doc/README.md` and has a PascalCase file name. |
| `check-sigsetjmp-shape.py` | Every `sigsetjmp()` has a `JmpCtxScope` in effect, `savemask` `::CRASH_PROTECTION_SAVEMASK` (the `guards.h` constant: 0 on macOS, 1 elsewhere; a literal is rejected), and a landing pad that starts with `SIGNAL_HANDLER_UNWIND_AFTER_LONGJMP();` then `<scope>.restore();` (the `guards.h` pattern). The glibc cancellation buffer in `libraryPatcher_linux.cpp` is the one exception. |
| `check-cpp-exceptions.py` | Native code under `ddprof-lib/src/main/cpp` never uses C++ exceptions: no `throw`, `try` or `catch` keyword and none of the listed throwing std helpers (`rethrow_exception`, `throw_with_nested`, `__cxa_throw`, ...), after blanking comments and string literals. Bugs are `assert`/`abort`, expected failures are error codes (`AGENTS.md`, "C++ exceptions"). The exception list starts empty. |
| `check-tracked-artifacts.py` | No tracked path under `docs/sphinx/` or `.sphinx/`, and no `*.scratch*` path. |
| `check-copyright.py` | Source files the branch adds or modifies since `--base` (default: the PR base in CI, else `origin/main`) follow the `AGENTS.md` copyright rule. |
| `check-claude-md.py` | `CLAUDE.md` is the canonical stub that imports `AGENTS.md`, or the redirect to `AGENTS.md`; `--write` restores the stub. |
| `check-knowledgebase.py` | Every tracked `.knowledgebase/memories/` file carries cairn's required memory frontmatter. |
| `check-skills.py` | Every tracked `.agents/skills/` skill has loadable frontmatter, `.claude/skills` links to it, and `AGENTS.md` names only existing skills. |
| `check-native-agents.py` | The native-code instruction file named in `.agents/native-agents.json` reaches all agent harnesses from the same directory list: each listed directory has a `CLAUDE.md` stub that imports the file, every nested `CLAUDE.md` is listed, and the root `AGENTS.md` names the file and each directory. |
| `check-doc-links.py` | CommonMark links, images, reference definitions and HTML `href`/`src` in tracked and unignored Markdown resolve to repository paths, apart from the `KNOWN_BROKEN` list. Inline diagnostics use the containing block's first line. |

`.githooks/pre-push` runs `check-copyright.py` and `check-claude-md.py` on every pushed branch commit, so a violation stops the push before CI sees it (see `review-marker.py` below for the trust model). Set `branch.<name>.gh-merge-base` for a branch stacked on another feature branch. A push to a branch with an open PR that passes those gates warns to re-verify the PR description against the pushed commits; the warning never blocks.

**Usage:**
```bash
./utils/check-doc-index.py                 # any one check
./gradlew :ddprof-lib:qualityChecks        # dependency-free source scripts plus the signal-reachability check on ELF
python3 -I utils/check-doc-links.py        # after optional guard parser setup
```

The `markdown-links` job runs the link checker separately from `qualityChecks`.
The `script-tests` job runs the hermetic `utils/tests/*.sh` suites with Node.js 22 for
the Pi and OpenCode adapter cases; the `guard-tests` job installs the parsers and runs the two parser-dependent
suites (`test_doc_links_guard.sh`, `test_pi_permissions_floor.sh`).

#### Guard parser setup

Use Python 3.10 or newer. From a trusted checkout in a regular terminal, run:

```bash
python3 -I utils/install-guard-parsers.py
```

Setup installs checksum-pinned Markdown wheels and the Bash parser under
`~/.local/share/ddprof/guard-parsers/`. Use `--markdown-only` to omit the Pi parser.
CI runs setup explicitly. In interactive sessions, Pi and Claude Code can show a startup
hint when the optional assets are missing. Hooks never install or download code. Do not
install from an untrusted checkout or share the install directory with untrusted writers.

Enable the Markdown write guards only in sessions that trust their agent configuration
and adapter code. The adapters verify the checker script and start it under isolated
Python. The checker loads the installed parser, not a parser from the checkout. When the
parser is missing, the checker exits with an environment error. CI fails; the write guards
emit an unavailable-check diagnostic and leave the decision to the harness, as they do when
the checker cannot start, times out or dies by a signal. Write checks validate the whole
resulting document, so violations it already had block too, and limit the displayed
diagnostics without changing the verdict. CI reports all violations.

The Pi shell guard uses a Bash syntax tree to identify static command words. It is a
hygiene check, not a sandbox: it does not evaluate aliases or computed command names.
It skips the value of a launcher option it knows (`nice -n 5`, `env -u NAME`); after an
option it does not know, every later literal word is checked against the deny list. If the parser cannot load, Pi reports that the optional
check is inactive and leaves the decision to the harness. When the parser is loaded,
unparseable Bash is blocked if the deny list is active.

### `patch-dd-java-agent.sh`

Patches a `dd-java-agent.jar` with a locally-built ddprof library for quick local testing without a full dd-trace-java rebuild.

**Usage:**
```bash
DD_AGENT_JAR=path/to/dd-java-agent.jar DDPROF_JAR=path/to/ddprof.jar \
  ./utils/patch-dd-java-agent.sh
```

---

## Upstream Tracking

See [README_UPSTREAM_TRACKER.md](README_UPSTREAM_TRACKER.md) for full documentation.

### `check_upstream_changes.sh`

Wrapper to compare local files against a given upstream async-profiler commit and produce a change report.

### `track_upstream_changes.sh`

Core change detection and report generation logic.

### `generate_tracked_files.sh`

Identifies which local files should be tracked against upstream (based on async-profiler copyright headers).

### `check_contribution_candidates.sh`

Identifies divergences from upstream async-profiler that could be contributed back.

### `find_contribution_candidates.sh`

Core diff analysis and report generation for contribution candidate detection.

---

## Review

The OpenCode adapters (`.opencode/plugins/*.ts`, V1 and V2) share their directory
semantics, hook payload shape and spawn policy in `.opencode/lib/hook-adapter.ts`:
`repoRoot` (checkout top: hook lookup, `CLAUDE_PROJECT_DIR`, spawn cwd),
`sessionDir` (where tools resolve relative paths), and the per-call effective
`workdir`, with shell calls judged in both the session directory and the workdir
so a model-chosen `workdir` or an in-command `cd` cannot switch a policy off.
`patchPaths` reads only patch structural headers: after an Update header an
indented `*** <Action>:` line is hunk context, not a write target, so a diff
body quoting an example header cannot smuggle in a path; indented headers before
the first section and after Add/Delete/Move sections are still accepted.
Behavior is pinned by the payload-level contract matrix in
`utils/tests/test_opencode_plugins.sh`.

### `review-marker.py`

Records that the agentic pre-PR review covered a branch, and checks it. Used by the `pre-pr-review` skill, `.githooks/pre-push` and the `require-fresh-review` hook, which runs in Claude Code (`.claude/hooks/`) and, through the thin adapter `.pi/extensions/require-fresh-review.ts`, in Pi. Pi loads project extensions only after project trust is granted.

- The marker certifies commits: `write` refuses uncommitted tracked changes and records the `git patch-id --verbatim` (git 2.39+) of the diff from the merge base to `HEAD`. An advancing base or a clean rebase keeps it fresh, unless the base changed lines next to the branch's hunks (context lines anchor each hunk's position, so this errs toward stale). Any change to the branch's diff, whitespace or position included, makes it stale. Untracked files are ignored.
- The hook gates only this repository's PRs. It lets through a command that, as typed, is one plain `gh [-R OWNER/REPO] pr create|new|ready` call made only of letters, digits, spaces and `._:/=@'",+-` (no expansion, operator, redirection, comment, line continuation or flag cluster), whose single `-R`/`--repo`, or for `ready` an `https://github.com/.../pull/N` URL, names a repository that shares neither owner/repo, repo name nor GitHub fork network with `DataDog/java-profiler` or any of the checkout's remotes (every fetch and push URL git uses, after `insteadOf`, all of which must be `github.com` URLs). Flags the hook does not know keep the command gated. Everything else, including `GH_REPO` and `cd`, stays gated.
- Markers live in `<git-common-dir>/review-markers/` (one file per branch, named by hash), shared by all worktrees and never committed.
- `install-hook` writes a shim to `<git-common-dir>/hooks/pre-push` that resolves an exact commit OID (`git show-ref --verify --hash`, never a tag fallback) from `refs/ddprof-policy/main` first, else `refs/remotes/<remote>/main` for a remote whose fetch URLs all resolve to `github.com/DataDog/java-profiler` (checking `origin` first; in Bits Code sandboxes with `SANDBOX_IDENTITY`, also `https://code-gen-sandbox.datadog.com/github.com/DataDog/java-profiler` or `/githttp/<org>/<base64url(repoID)>` whose decoded repo ID is `github.com/DataDog/java-profiler`). It loads `.githooks/pre-push` from that commit OID — refusing legacy hooks that hardcode `refs/remotes/origin/main` when resolved from another ref — and `.githooks/pre-push` and the Claude Code hook load their helpers the same way under `python3 -I`, so neither the checkout nor a fork `origin` is executed or imported. When that canonical commit exists at a pre-gate commit lacking the scripts, both hooks allow everything; when no canonical policy ref exists, both fail closed for gated actions (exemptions such as branch deletions, tags, foreign-repo PRs, and `gh pr ready --undo` still pass) and print `git fetch <remote> main:refs/remotes/<remote>/main` when a canonical remote exists or `git fetch https://github.com/DataDog/java-profiler.git main:refs/ddprof-policy/main` in fork-only clones. In a shallow clone where `git merge-base` has no common ancestor with the base, `review-marker.py` fails with a shallow-history deepening hint (`git fetch --unshallow origin`). Out of scope: Claude Code runs `.claude/` hooks from the session's own checkout under its workspace-trust model. It never sets `core.hooksPath`, which would replace global hooks such as Datadog's secret scanner; those chain to `.git/hooks`.
- The same shim also runs `check-copyright.py` and `check-claude-md.py` from that ref (see Source quality checks).
- For `gh pr create`, the Claude Code hook also runs `.github/scripts/check_pr_ticket.py` from that ref on the PR title and body; a command it cannot judge passes, and the CI `PR ticket reference` workflow checks it.
- For `gh pr ready`, after the marker check passes the hook also blocks when the PR description was last edited before the PR's head commit. One GraphQL `node(id:)` query reuses the PR gh itself resolved and compares the body's `lastEditedAt` (`createdAt` fallback) with the head commit's date from `commits(last: 1)`, pinned by the query's own `headRefOid` matching the marker-approved commit: GitHub's `updatedAt` also moves on comments and pushed commits, `commits` returns only its first page, and a PR that moved between the two calls cannot be dated. A head commit dated in the future (a broken committer clock) fails open, since no description edit can postdate it. The probes fail open. gh resolves a bare `gh pr ready` against the directory it runs in — the payload's `command_cwd` — so the implicit-PR lookup and the description probe read that directory, while the marker check stays judged per directory; the session-directory spawn of a `workdir` command therefore never judges the session branch's own PR. When that resolved PR lives in another repository — sharing neither owner/repo, repo name nor GitHub fork network with the checkout's remotes — the java-profiler marker check does not apply to it and the command passes, while explicit flags or URLs naming a repository keep the enforcement they had.
- Exit codes: 0 fresh, written or installed; 1 missing or stale; 2 usage or environment error (e.g. missing base ref, git older than 2.39).
- Known limits, all accepted:
  - An edit moved between two places whose surrounding lines are identical keeps the same digest, because hunk positions are left out so that rebases stay fresh.
  - The marker check itself always runs on every gated push and every gated ready command; a fresh marker only avoids the block. Neither hook notices an open PR retargeted to a base other than the marker's; `pre-push` probes gh for an open PR on every branch push that updates an existing remote ref, so a fresh marker does not skip the network entirely.
  - A branch pushed under another name (`git push origin fix:topic`) is found by `pre-push` but not by `gh pr ready`, which blocks rather than allows.
  - A rebase or `git push --force-with-lease` replay rewrites commit dates, so the head commit is newer than the description and `gh pr ready` blocks until the body is re-saved (re-saving the identical body moves `lastEditedAt` and clears it).
  - The description gate dates the head commit by its committer timestamp, which is backdatable (`GIT_COMMITTER_DATE`) and old when an existing older commit is force-pushed as head; such a head passes the freshness gate even though the pushed code predates the description edit.
  - `refs/ddprof-policy/main` takes precedence over `refs/remotes/<canonical>/main` so an explicit recovery fetch overrides a stale tracking ref, and is not updated by `git fetch origin`; re-fetch it to refresh policy in fork clones, or delete it (`git update-ref -d refs/ddprof-policy/main`) once a canonical remote's `main` is fetched.
  - Git does not record the source URL that populated a cached tracking ref; changing a remote's URL locally (`git remote set-url`) without fetching leaves the prior commit in `refs/remotes/<remote>/main`. Local `.git/config` mutation is outside the untrusted-checkout threat model (an actor with local write access can already edit `.git/hooks/` or `.claude/`).

**Usage:**
```bash
git fetch origin main:refs/remotes/origin/main                                       # single-branch canonical/Bits Code clone (policy + PR base)
git fetch https://github.com/DataDog/java-profiler.git main:refs/ddprof-policy/main  # fork-only clone (policy ref; re-run to refresh, or delete once a canonical remote is fetched)
# Set POLICY_OID to a verified canonical policy commit (see .agents/skills/pre-pr-review/SKILL.md):
policy_source=$(git show "${POLICY_OID:?Set POLICY_OID to a verified canonical policy commit}:utils/review-marker.py") &&
  python3 -I -c "$policy_source" install-hook
./utils/review-marker.py write --tool sphinx --session <id> --base origin/main
./utils/review-marker.py check                                   # current branch
./utils/review-marker.py check --branch <b> --commit <sha>       # as pre-push does
bash utils/tests/test_review_marker.sh                           # tests
```

### `babysit-pr.py`

Deterministic driver of the `babysit-pr` skill; `babysit_pr_policy.py` holds its pure decision logic. The session runs `start`, `apply-handoff`, `push-and-reply` and `resolve-handoff` in its own checkout; the worker runs `wait`, `ack`, `reply`, `trigger-bits` and `stage-handoff` in its worktree. Every command prints one JSON object.

- Run state is `<git-common-dir>/babysit-pr/pr-<n>.json`, shared by all worktrees, written under an `flock` with atomic rename. It carries `bits_triggered`, `bits_rerequested`, `replied` (entries namespaced by originating resource — `inline:<id>`, `issue:<id>`, `review:<id>` — because GitHub uses separate id spaces) and `retried_runs` across runs.
- `wait` polls the GitHub REST API only (10 minutes, 20 after three idle polls) and returns within 8 minutes: every call it makes is capped at the time left in the slice. A cancelled check counts as pending, never as a failure: `ci.yml`'s concurrency group cancels superseded runs; cancelled checks that no newer run replaces, with no check failing, wake the worker once. A failed job whose workflow run still has a job in flight neither reruns nor wakes the worker until the run completes. Without waking the worker it reruns a finished, failed GitHub Actions run once (only after re-reading the live PR still open at the polled head — a re-read that fails or runs out of the slice skips the rerun and leaves it for the next poll; recorded before the request; retried when GitHub answers that the run is still going), posts `@datadog review` once per head (repeated when the post's outcome was not recorded) when Bits is pending on a green or draft head, and stops the run when the PR closes, the two-hour cap passes, or CI, Bits and every trusted thread are done and no event awaits the worker. Other findings from trusted authors (the PR author, admin/maintain/write collaborators, the Bits gate's `TRUSTED_BOT_IDS` read from the base repository's default branch, pinned bot accounts bound by id) are returned as events, with the full comment body, until the worker acks them.
- `stage-handoff --kind fix` requires staging from the worker worktree (never the session checkout), the worker's HEAD to be the PR head, every changed file to match the `babysit-scope-guard.py` allowlist and the declared `--scope`, and no ignored untracked files under module source directories; it stages through a temporary index and records the staged **tree OID**, pinned under `refs/babysit-pr/pr-<n>-handoff` so a gc cannot prune it. No patch bytes are captured or compared. `--reviewers` accepts only authors of `CHANGES_REQUESTED` reviews on the PR. `apply-handoff` refuses untracked files and sequencer state, re-derives the mode, type and scope guards from the staged tree itself, makes the checkout's index exactly that tree, commits with the checkout's signing config and refuses a commit whose signature does not verify (`%G?` must be `G`; SSH keys need `gpg.ssh.allowedSignersFile`) or whose tree differs from the staged one, restoring the base tree; after a crash between commit and state save it adopts the signed single-parent commit carrying the handoff tree.
- `worktree --dir <dir> --head <sha>` creates a unique `*-babysit-<id>` branch at the approved SHA, if GitHub still reports that head. A worktree is not a sandbox. Provision the worker's instructions alongside the trusted driver, not from the worker checkout.
- Code and policy that gate the run (`review-marker.py`, `bits_review_gate_policy.py`) are read from the freshly fetched default branch of the base repository's remote only, never from the PR's base ref (`start` and every trust refresh fetch it first); a stale ref, a missing file or `TRUSTED_BOT_IDS` literal — parsed as a Python AST, not scraped digits — is an error, never a fallback to the checkout. The base remote must have one effective fetch URL that names the PR's base repository. The push remote must have one effective push URL that names the PR's head repository. The driver refuses endpoints that Git would rewrite again when passed literally. `worktree` fetches `refs/pull/<n>/head` from the verified base endpoint before checkout.
- CI deduplication uses the producing app, check name and workflow ID. A re-trigger supersedes older results from the same workflow; another workflow with the same display name stays separate. When the ID is unavailable, the driver uses the check suite instead.
- A successful due poll replaces actionable work with what still qualifies. A failed refresh does not deliver the old queue. The stop summary keeps prior acknowledgments separately from the pending queue.
- Review events have a namespaced `source` and a versioned `key`. Pass the exact `key` to `ack`, `reply --ack`, or `stage-handoff --ack`. Replies and handoffs that cite review keys recheck the current bodies and trust before acting, and refuse when the PR closed or moved off the watched head; a bare `reply` without `--ack` gets the same checks against its target's delivered event. Every queued reply in a `stage-handoff --replies-file` names the delivered event it answers (`"event": "<key>"`), and staging refuses it unless that version is still current. Permission verdicts bind to the account ID and login and expire.
- Review replies use `review:<id>` receipt keys even though they travel as issue comments. The scope-guard allowlist that gates staging is loaded from the driver's trusted provisioned directory, not the PR checkout; the PR's own copy gates only direct worker pushes, and the human review of each handoff's file list is the check on it.
- `push-and-reply` refuses a new push after the two-hour cap, a rebase handoff with an empty replay, a replay that does not contain the fetched base, or a merge above that base, unsigned outgoing commits (for a rebase, those above the fetched base), and any fix HEAD that is not a signed, file-set-preserving child of the handoff base or commit (an amendment or an appended commit may edit content but never widen the declared files). It checks the review marker against the candidate SHA and PR base, then records `pushing` with that SHA. Before a new send or retry, it checks that the PR is still open on the same target with the head the handoff expects, and that time remains after that check.
- Git updates `<sha>:refs/heads/<branch>` with `--no-follow-tags` and a lease on the handoff base at the head repository's single push URL. The lease protects the branch tip, not whether the PR closes or changes target after the final GitHub read.
- On restart, `push-and-reply` uses the recorded SHA, not the current checkout. An exact PR-branch tip at that SHA confirms landing. An advanced tip or merge also confirms landing if it contains the candidate and the lease base did not. Recovery does not adopt the newer tip as the watched head. A previously committed fix has a known SHA; a staged rebase alone does not. If the PR is open and the remote is still at the lease base, the driver can retry the same candidate after rechecking the push guards.
- The driver records `pushed`, the expected and previous heads, the push history and the spent round together, before posting any queued reply. A retry then resumes the outstanding replies, even past the cap. Posted and permanently rejected replies use `<kind>:<id>` keys; `replies_dead` reports the rejections, in the command output and in the stop summary. `reply` also posts from a `waiting_parent` run (the session's decision replies), while staging and Bits re-requests stay running-only. `stop` refuses a committed fix or a recorded landing whose replies are outstanding. For an unconfirmed push, `stop --park-push` stops the run without dropping its handoff. `start` cannot replace that handoff and `resolve-handoff` cannot discard it. `push-and-reply` can finish replies from a parked run if it confirms landing, but cannot send a new push.
- A failed or budget-skipped status-comment update never fails the command that saved its work: the output carries `"status_update": "deferred"`, and every later status update (the polls inside `wait`, `stop`, `start` and the other commands) retries it. The status comment carries a per-run marker; a `start` resuming a run whose ambiguous POST landed adopts that comment instead of posting a duplicate, a fresh `start` takes over a comment it still cannot update, and a deleted comment is replaced by a new one.
- A moved head blocks the poll: `head_moved` is the only event until the session decides (`resolve-handoff --adopt-head` follows it), and a head GitHub still reports right after the session's own push is treated as lag, not as a move. A return to an already-decided head — one the session replaced with its own push or adopted with `--adopt-head` and has since moved off — voids that decision and re-surfaces the move only when the branch ref itself points at that head; any other tip keeps the lag treatment. A move the worker acked but the session has not adopted yet is still the pending decision and is not re-delivered. The two-hour cap stops a running worker even with a full inbox. Pending events stay in the stop summary. Worker writes check the cap before posting or saving a handoff. `trigger-bits` requires an open PR on the watched head, a pending Bits failure event, and a current Bits failure.
- Every `gh`/`git` call has a timeout; reads retry, writes run once. `BABYSIT_GH`, `BABYSIT_REPO`, `BABYSIT_SLEEP_SCALE` and `BABYSIT_ALLOW_LOCAL_REMOTE` exist for the tests.
- In a worker worktree, `wait` writes `build/babysit-pr-<n>.json` with an empty scope, so `.githooks/pre-push` refuses a direct push from the worktree.

**Usage:**
```bash
python3 utils/babysit-pr.py --help
bash utils/tests/test_babysit_pr.sh                              # tests
```

### `gradle-command-policy.py`

Denies shell commands that run `gradlew` directly instead of through `.claude/commands/build-and-summarize`, except `gradlew --stop` and `gradlew --version`. Reads the command on stdin; exit 2 with the reason on stderr denies it. The `require-gradle-wrapper` hook runs it in Claude Code (`.claude/hooks/`) and, through `.pi/extensions/require-gradle-wrapper.ts`, in Pi.

- The hook loads the policy from the same verified canonical commit OID (`refs/ddprof-policy/main` first, else `refs/remotes/<canonical>/main`, including the Bits Code sandbox Git proxy when `SANDBOX_IDENTITY` is set) with `python3 -I`, like `review-marker.py`; it allows everything when that commit lacks the policy, and fails closed with the canonical remote or `refs/ddprof-policy/main` fetch hint when no canonical policy ref exists (accepted bootstrap cost: any command mentioning `gradlew`, including read-only or `--stop`/`--version` forms, is blocked until the canonical policy ref is fetched so command classification stays in one trusted policy file).
- Deny by default: the command is split into simple commands at `;`, `&`, `|`, parentheses, braces, backticks and newlines, and any simple command that names `gradlew` is denied unless it starts with a read-only tool (`cat`, `grep`, `git`, `ls`, `find`, `echo`, ...). Quoted scripts such as `bash -c '...'` are checked the same way. So `if ./gradlew test`, `env -u X ./gradlew build` and `> log ./gradlew build` are denied without listing each prefix.
- Accepted false blocks: a non-reader command that only names the file, such as `mv gradlew gradlew.old`, and heredoc lines that start with `./gradlew`.
- Not covered: indirection such as `G=./gradlew; $G build`, a system `gradle`, and allowed tools that run their arguments, such as `find . -exec ./gradlew build \;`, an `awk -f` script that calls `system()`, or a git alias. The hook stops accidental direct runs, not deliberate ones.

**Usage:**
```bash
echo './gradlew build' | python3 utils/gradle-command-policy.py   # exit 2
bash utils/tests/test_gradle_hook.sh                              # tests
```

### `knowledgebase-write-policy.py`

Denies agent file-tool writes into `.knowledgebase/`, which only the cairn skills write. The `protect-knowledgebase` hook runs it in Claude Code (`.claude/hooks/`, for Edit, MultiEdit, Write and NotebookEdit) and, through `.pi/extensions/protect-knowledgebase.ts`, in Pi (edit and write). It loads from the verified canonical policy ref (`refs/remotes/<canonical>/main` or `refs/ddprof-policy/main`, never a fork `origin`), or from the checkout when no canonical ref carries it yet. The hook itself runs from the checkout, so it guards against accidental agent writes, not a hostile branch. Shell writes are not covered; `check-knowledgebase.py` is the backstop.

**Usage:**
```bash
echo .knowledgebase/memories/x.md | python3 utils/knowledgebase-write-policy.py   # exit 2
bash utils/tests/test_knowledgebase_guard.sh                                     # tests
```

---

## CI / Ops

### `update-sonatype-credentials.sh`

Updates the Sonatype (Maven Central) OSSRH credentials stored in AWS SSM, used by the CI publish pipeline.

**Prerequisites:**
- AWS CLI authenticated with `ssm:PutParameter` permission

**Usage:**
```bash
./utils/update-sonatype-credentials.sh <username> <token>
```
