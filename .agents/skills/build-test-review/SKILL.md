---
name: build-test-review
description: Implement a PROF Jira ticket whose Design, acceptance criteria and Build plan are accepted, by running implementation, review and test sub-sessions from a checklist on the ticket, up to a reviewed local branch. Use when asked to implement, build or carry out such a ticket. For such a ticket, this skill takes precedence over the cairn dev-process and sphinx implement skills.
---

# Build, test and review

This session is the orchestrator. Only the orchestrator writes to the ticket and writes
the review marker. Sub-sessions return reports. The engineer is the person who asked
for the build. The `ticket-writing` skill applies to every ticket edit and comment.

1. **Preconditions.** Read the ticket and any linked Design or Build plan. The ticket
   must record a sign-off for the Design, acceptance criteria and Build plan. If one is
   missing, stop. Tell the engineer which sign-off is missing, and suggest that they
   finish the Design phase first, with the `work-planning` skill. Do not start that
   phase. Otherwise create the task's worktree and branch, with these values:
   - `<root>` is the main checkout's root:
     `git rev-parse --path-format=absolute --git-common-dir` prints `<root>/.git`.
     If the printed path does not end in `/.git` (a submodule, a bare repository,
     a `--separate-git-dir` clone), stop and ask the engineer.
   - `<path>` is `<root>/.claude/worktrees/<name>`. `<name>` is the ticket key in
     lower case, for example `prof-1234`. When the Build plan has several PRs, each
     PR gets its own worktree, and each name ends in `-pr<id>`, with the PR's id as
     the Build plan writes it: `prof-1234-pr1`, `prof-1234-pr1a`.
   - `<start>` is `refs/remotes/origin/<base>`, with the base that the Build plan
     names. A stacked PR starts from the local branch of the PR below it,
     `refs/heads/<branch>`: create its worktree once that branch has its commits.

   In Claude Code, if this session did not start in `<root>`, stop before creating
   anything and ask the engineer to restart it there: only then is the worktree one
   of the session's working directories, so the shell stays in it and the review
   gate checks it without a `cd`.

   If `<root>/.git/info/exclude` has no `.claude/worktrees/` line, append one: it
   applies on every branch, and `.gitignore` only on branches that have the line.
   Then pick the first case that applies. Never use `-B`: it resets the branch, and
   its local commits are lost.
   1. `git worktree list` shows the branch at `<path>`: reuse that worktree.
   2. It shows the branch checked out anywhere else: stop and ask the engineer; do
      not move or remove that checkout.
   3. `git show-ref --verify --quiet refs/heads/<branch>` succeeds: run
      `git worktree add <path> <branch>`.
   4. Otherwise run `git worktree add -b <branch> <path> <start>`.

   In Claude Code, enter the worktree with `EnterWorktree` `path:`, which keeps the
   file tools out of the main checkout. Do not use `EnterWorktree` `name:`: it
   cannot set the branch name or `<start>`. An entered session refuses `git` inside
   `$(...)` and cannot add a worktree under `<root>`: to create the next PR's
   worktree, leave with `ExitWorktree` `keep`, create it, then enter it with
   `path:`. Before working in another existing worktree, enter that one with
   `path:`.

2. **Checklist.** Derive a "Sub-sessions" section from the Build plan and add it to the
   ticket description. It needs no separate sign-off; the engineer can edit it. It
   names the branch, the worktree as `.claude/worktrees/<name>` in the main checkout
   and by its absolute path, and the base, then has three parts, in run order: S1
   Implement, S2 Review and S3 Test. Each part lists its checks as checkboxes and
   ends with a "Done:" line that names its output. Each part is self-contained: a
   fresh session can do it from the ticket alone; Pi S1 also receives the pinned checkout
   identity from its parent.

3. **Sub-sessions.** Before S1, apply the [reviewer table](../pre-pr-review/SKILL.md#reviewer-table)
   to the planned scope and verify that an approved reviewer is available where it
   will run. If not, stop before implementation and arrange a fresh-review handoff.
   In Claude Code, run each sub-session as a fresh subagent: the
   `Agent` tool with `general-purpose`, never `fork`, which inherits this conversation.
   The prompt names only the ticket, the part, the worktree and, for a fix round, the
   triaged findings or the failed checks, quoted, and any `blocked` check that the
   engineer accepted (step 5). Never give your own view of the
   change or of its defects. Tell the sub-session to read its part on the ticket, to
   write nothing to the ticket, and to return a report.
   - **S1 Implement** changes the code. It does not start another orchestration
     skill, such as the cairn `dev-process` pipeline or `sphinx:implement`. It runs the
     `local` acceptance criteria, the checks that `verify-profiler-change` names for
     the kind of change, and the `pre-pr-review` step 2 self-checks. It commits
     locally only when they pass, or when its prompt quotes the engineer's
     acceptance of a check that stays `blocked`. Otherwise it reports without a
     commit. It does not push. Its report names the commit and each check as
     `passed`, `failed`, `blocked` or `inconclusive`.
   - **S2 Review** runs the reviewer as `pre-pr-review` step 3 says: the
     [reviewer table](../pre-pr-review/SKILL.md#reviewer-table) and its fallback, and
     the [fresh-context](../pre-pr-review/SKILL.md#fresh-context) brief. It names the
     range explicitly, reports the findings and fixes nothing.
   - **S3 Test** runs the `test-drive` acceptance criteria in a fresh clone of the
     candidate commit, never in the worktree. Each drive runs without MCP servers and
     with only the tools that its criterion needs: for example `claude -p` with
     `--strict-mcp-config`, `--tools` to limit the available tools, and
     `--allowedTools` to permit them. Never skip hooks or bypass permissions. It
     reports each criterion as `passed`, `failed`, `blocked` or `inconclusive`, with
     the commit, the harness and its version, and the observed result. It changes
     nothing on the branch.

4. **Loop.**
   1. Run S1.
   2. Run S2: on the first round from the merge base with the base, later on the fix
      range.
   3. Triage. Check each finding against the code at the candidate commit, drop what
      does not hold, and set its severity as the `pre-pr-review`
      [Findings](../pre-pr-review/SKILL.md#findings) step says. Send the findings to
      fix to a new S1 run, then go to 2. That step's rules decide when the rounds stop,
      and its round limit takes precedence over this loop.
   4. Run S3 only after a review round that left no Critical or High finding open. A
      failed check goes to a new S1 run like a finding, its fix goes to S2, and then S3
      runs again for each check whose result does not carry forward.

   Evidence binds to a commit. After each new commit, the orchestrator decides for
   each earlier S3 result whether it
   [carries forward](../../../doc/WorkTracking.md#carry-forward), and records each
   carry-over on the ticket. Every other earlier S3 result, except a `blocked` one, is
   stale under that rule until S3 runs on it. After each step, update the checklist on
   the ticket.

5. **Stops.** Stop and ask the engineer when:
   - a finding or a test result needs a change to the accepted Design or acceptance
     criteria. Propose the change; after the engineer accepts it, amend the ticket as
     `work-planning` says, then continue;
   - a sub-session reports a required check as `blocked`, or as `inconclusive` after
     running it on the current candidate. A result that is only stale under step 4
     does not count, and a carried-forward result is current. Do not close until each
     required check has passed, or the engineer accepts the gap;
   - the round limit of the `pre-pr-review` Findings step is reached;
   - the next run is likely to exceed the `pre-pr-review`
     [Cost](../pre-pr-review/SKILL.md#review-cost) budget;
   - the same failure, or the same class of defect, comes back after a fix round.
     Propose to move it to its own ticket.

6. **Close.** Tick the checklist and post the evidence table as `ticket-writing` says.
   The commits are not pushed yet: name them by hash, and add the links after the
   engineer pushes. Then run `pre-pr-review` step 0 and steps 4 to 7 in this
   session. The S2 reviews are its step 3 reviews, its step 4 fixes go through S1 as
   in step 4 above, and the marker names this session. For its step 7, use the
   sub-session reports and this session's own mistakes. Do not push and do not open
   a PR: tell the engineer that the branch is ready, and that they open the PR with
   the `pr-writing` skill.

## Pi

Before S1, verify native delegation, an approved reviewer, and a supported S3 launch
with no MCP servers and project guards enabled. Repeat preflight for each PR worktree.
If a prerequisite is missing or unverified, stop before implementation and name it.
Arrange an approved manual handoff or report `blocked`. A handoff does not waive
review or authorize a marker.

**Before launching S1**, pin the canonical ticket worktree path, branch and full start
SHA. Run the checkout commands below with `python3 -I /trusted/path/workflow_checkout.py`,
using an independently trusted copy of this skill, not the target checkout's copy. Make the
copy as in [regression-drive.md](regression-drive.md), with `pre-pr-review/` beside it.

Run `worktree <absolute-worktree> <branch> <start-sha> <approved-startup-sha>`. Choose the
approved startup SHA independently (for example, the trusted policy SHA or an engineer-approved
startup commit). The guard runs Git without system or global config, attributes or hooks, and
rejects local config that can name a command, filter, include or object source. It then matches
the startup paths and every `AGENTS.md` and `CLAUDE.md` to raw blobs hashed against their IDs,
before `git status` runs. It rejects local and ignored overlays and allows only the repository's
`.claude/skills` link to the verified `.agents/skills` directory.

Use an explicit native child profile. The supported starting point is Pi 1.9.1 with
pi-subagents 0.90.0 and a project agent with an explicit `extensions` list. Use the literal
checkout root to resolve each path, not the parent's cwd:

- `.pi/extensions/babysit-pr.ts`
- `.pi/extensions/native-agents.ts`
- `.pi/extensions/protect-knowledgebase.ts`
- `.pi/extensions/require-fresh-review.ts`
- `.pi/extensions/require-gradle-wrapper.ts`

Before launch, record the actual runner versions, resolved agent and exact extension paths,
including runner runtime modules, tool-selected extensions, `subagentOnlyExtensions` and
host-required guards. The explicit list does not remove host-required extensions. Verify all
resolved paths, bytes and dependencies independently. An approved read-only observer can
attest the loaded set; this profile does not cover arbitrary ambient or host extensions.

Verify effective agent files, global and ancestor context, settings, shell and Git
configuration, interpreter and package inputs, and the approved provider/model. For Pi's
model registry, check the effective `models.json`, model store and auth source privately;
record the resolved provider/model, not credentials. Verify any provider extension and its
dependencies. Reject unexpected or unverifiable inputs before launch; do not clean the
checkout to pass preflight.

Launch native background Pi (`async: true`, `worktree: false`) with the literal
absolute ticket worktree as `cwd` and no inherited conversation. Include the parent's
pinned path, branch, start and approved startup SHAs in the S1 prompt. Before its first
edit, S1 independently checks the expected identity and clean checkout and records its
session ID, the benign probes `false && ./gradlew help` and `false && gh pr create`, and a
permitted `git status --short --branch`. `false` prevents the underlying commands from
running without their hooks. The Gradle probe must be denied. The PR probe must be denied
unless trusted `RM check` reports a fresh marker for the start SHA; then record its verdict.
The probes confirm hook behavior, not startup provenance.
S1 is the sole implementation writer. Repeat
parent and child checks for every fix run at its new pinned start SHA. If a started
run fails, stop without switching runners. `cd` does not persist across Pi tool calls.

**S2:** Use the first matching reviewer row for the actual committed range and each
fix range. Native Sphinx workers supply fresh review context; use a fresh native run
for `/code-review` when selected. Repeat the startup checks before any new trusted Pi
session that loads project files from the candidate worktree.

The parent verifies each report's terminal state, exact base and head and coverage
of the final certified range before close. Retain the reviewed full-range merge base
separately from a fix-round base. A partial, failed or mismatched report is not a pass.

**S3:** In the implementation checkout, the parent pins the trusted policy SHA from the ref
that the project hooks load (`refs/ddprof-policy/main` if present, else canonical `origin`'s
`main`) and runs `clone-test <candidate-sha> <policy-sha> <approved-startup-sha>`. The clone
has no remote and holds the policy as `refs/ddprof-policy/main`. Save the printed literal
clone path and S3 clone ID as parent-owned launch inputs. Do not derive either from the test
session or substitute the regression fixture parent.

In a separate tool call, run `checkout-test <literal-clone> <clone-id> <candidate-sha>
<policy-sha>`. Then make the execution copy with `cp -a` of the clone into a new, empty
parent-owned directory, and run `s3 <literal-clone> <clone-id> <candidate-sha> <policy-sha>
<approved-startup-sha> <execution-copy>` from the clone before launch. The guard requires the
issued standalone checkout, detached at the reviewed commit. It matches source types and raw
bytes to the candidate and rejects untracked and ignored overlays. In the execution copy, it
requires the candidate's `HEAD` and tracked bytes, and allows only untracked entries that the
candidate's ignore rules ignore, such as build outputs.

Launch the [dedicated Pi S3 profile](regression-drive.md#pi-s3-profile) with the approved
real provider/model and real project guards. Pi keeps its provider credentials outside the
Linux command sandbox: every S3 command runs read-only in the issued clone, without Pi's
environment, home directory or network, and writes only to a parent-made execution copy and
scratch. Save evidence of no MCP servers tied to that launch, session, issued clone and
candidate. A scripted probe is not an acceptance run.

In S3, confirm both benign project-guard denials. Run each acceptance check as one sandboxed
command that runs `s3` with the pinned inputs before and after the build:
`<s3> && (cd <execution-copy> && <build>) && <s3>`. Build in the execution copy, never in the
issued clone. The parent checks this bracketing in the `S3_EVIDENCE` command log. Keep the
implementation branch unchanged. Missing isolation evidence is `blocked`; wrong checkout or
revision is not passing evidence.

**Close:** Only the parent records Jira evidence and writes the marker. After S2 and S3
pass, use the same canonical worktree, branch, reviewed full-range merge base, tested tip
and trusted policy SHA. The guard rejects ambiguous refs, multiple merge bases, replacement
refs, grafts, shallow histories and Git environment overrides. Run the guard and existing
`RM write` together in that worktree. `marker-source` emits the policy's marker writer from
hash-verified objects, so no textconv or filter can change it. Keep the same trusted Git
configuration and object view as the review; do not allow concurrent writers, ref or config
changes, or fetches during review or close. For example:

```bash
(
  set -euo pipefail
  cd -- '/absolute/candidate/worktree'
  python3 -I '/trusted/copy/workflow_checkout.py' close '/absolute/candidate/worktree' \
    '<branch>' 'origin/<base>' '<reviewed-merge-base>' '<tested-tip>' '<trusted-policy-sha>'
  python3 -I '/trusted/copy/workflow_checkout.py' marker-source '/absolute/candidate/worktree' \
    '<trusted-policy-sha>' | python3 -I - write \
    --tool '<reviewer>' --session '<parent-session>' --base 'origin/<base>'
)
```

Use `pre-pr-review`'s existing marker fallback only if the policy commit is verified and
its marker script is absent. A failed guard or unreadable policy is not absence. A changed
merge base needs review coverage; a new tip invalidates prior test evidence. Keep the
existing round, cost and marker rules.

See [Regression drive](regression-drive.md) for the disposable workflow fixture.

## `gh` in test drives

A test drive that can call `gh` gets a stub first on its `PATH`. The stub passes the
listed read commands to the real `gh`, and records and refuses every other call:

```bash
STUB=$(mktemp -d); REAL=$(command -v gh)
cat >"$STUB/gh" <<EOF
#!/bin/sh
case "\$1 \$2" in
  "pr view"|"pr diff"|"pr list"|"pr checks"|"issue view"|"run view"|"run list")
    exec "$REAL" "\$@" ;;
esac
echo "gh \$*" >>"$STUB/refused.log"
echo "gh stub: refused: gh \$*" >&2
exit 1
EOF
chmod +x "$STUB/gh"; export PATH="$STUB:$PATH"
```

Report the content of `refused.log` with the drive's result.
