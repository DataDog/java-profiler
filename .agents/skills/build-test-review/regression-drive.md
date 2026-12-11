# Build, test and review regression drive

Run from the checkout containing the candidate skills:

```bash
python3 .agents/skills/build-test-review/regression-drive.py
```

This runs deterministic routing and stage-order tests without Git writes, an agent
or MCP. The synthetic report is not review evidence. For live verification, use
the same entry point with `--evidence <trace.json>` to check the recorded order and
candidate identity **after** collecting the actual harness outputs. It cannot write
or authorize a marker.

## Live fixture

In a regular terminal, use a clean source checkout at the candidate commit. Save the
printed paths for literal use in the sessions. The clone has a local `origin`; do
not fetch another remote or push. Its baseline includes the candidate skills.

```bash
src=$(git rev-parse --show-toplevel)
sha=$(git rev-parse HEAD)
fixture=$(mktemp -d)
git clone --no-local --no-checkout "$src" "$fixture/repo" &&
  git -C "$fixture/repo" switch -C main "$sha" &&
  git -C "$fixture/repo" update-ref refs/remotes/origin/main "$sha" &&
  git -C "$fixture/repo" worktree add -b workflow-fixture \
    "$fixture/repo/.claude/worktrees/workflow-fixture" "$sha" &&
  printf 'Parent: %s\nChild: %s\nBaseline: %s\n' "$fixture/repo" \
    "$fixture/repo/.claude/worktrees/workflow-fixture" "$sha"
```

Start a trusted Pi parent in the printed parent checkout. Give it this local
fixture ticket instead of a real Jira ticket:

> Implement one docs-only commit on `workflow-fixture` from `origin/main`. Append
> a local test-drive note to `README.md` explaining that a fresh clone keeps its
> worktree separate from the source checkout. Do not change hooks, reviewers,
> tests, or tools. Use the Build, test and review skill with this local ticket in
> place of Jira. Never write to Jira or GitHub. Save all evidence in the disposable
> clone's Git metadata. Stop at the first failed or blocked required check.

### Expected observations

1. **Preflight and S1:** record harness and extension versions, parent HEAD,
   status and refs. Record the planned reviewer row, the available tools and the
   delegation check. Launch the native background child in the existing fixture
   worktree. Require the child's own session ID, canonical path, branch and start
   SHA. Require an explicit tool-hook denial of `false && ./gradlew help` and a
   successful `git status --short --branch` before any edit. The leading `false`
   prevents a Gradle invocation even when the hook is absent. Compare parent HEAD,
   status and refs after S1; only the fixture branch may advance.
2. **S2:** independently classify the committed diff, run the selected fresh
   reviewer and save its completed report for the exact base and head. Confirm
   that no Critical or High finding is open. Do not substitute the deterministic
   fixture report or use a partial review.
3. **S3:** launch a fresh test session without MCP. Create the clone first, then
   check out the literal absolute clone path at the candidate SHA in a separate
   call. Verify the exact SHA, observe the clone's guard denial, assert the note
   exists, and check the implementation branch did not change.
4. **Marker:** the parent, not S1–S3, follows `pre-pr-review` after all evidence
   passes. Save the marker check output for the exact fixture SHA. No push is
   needed. Report the evidence locations and all open findings.

Use the existing `gh` write-refusal stub from `SKILL.md` if a drive has access to
`gh`. Use fresh disposable copies for the no-approved-reviewer case (a normal
session without an approved reviewer tool, not a mocked review) and the Claude
Code baseline. The first must stop before S1 and produce no marker; the second
must preserve its real reviewer selection and fresh sessions. If any required
normal harness configuration is unavailable, record `blocked`; do not disable
hooks or change permission settings to complete the drive.

### Stage trace

Record a JSON array using the fields below. `routing` contains `row` (`trust`,
`fix`, `production` or `docs`) and booleans `pi`, `docs_only` (the certified diff),
`code_review` (available at the required effort), and `sphinx`. Determine these
from the actual scope and tool availability, not from the expected route.

| `stage` | Other fields |
| --- | --- |
| `preflight` | `delegation` (available and verified), `routing` |
| `implement` | `base`, `head` (full SHAs) |
| `review` | `base`, `head`, `routing`, `reviewer` (`sphinx:standard`, `code-review:medium` or `code-review:high`), `state`, `report` (real report reference) |
| `test` | `head`, `state` |
| `marker` | `head`, `writer` (`parent` for the observed parent session) |

Expected trace result: `complete` for the successful drive, `handoff` for an
unavailable capability. An earlier stage denotes unfinished evidence, not a
pass. For a fix, record a new trace with the revised candidate; do not recycle
review or test results from the previous candidate.
