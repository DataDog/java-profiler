# Build, test and review regression drive

Run from the checkout containing the candidate skills:

```bash
python3 -B .agents/skills/build-test-review/regression-drive.py
python3 -B .agents/skills/build-test-review/test_workflow_checkout.py
```

These tests use synthetic traces and disposable local Git repositories, not an
agent or MCP. For the live drive, add `--evidence <trace.json>` to the first command
once the harness observations have been collected. The parent still authenticates
the actual reports and decides whether to write a marker.

## Live fixture

Use a normal, project-trusted harness with real reviewer tools and no Jira or GitHub
write-capable tools or credentials in the parent or delegated sessions. If the harness
cannot establish those conditions without bypassing permissions or hooks, report the
drive as `blocked`. Use the existing `gh` write-refusal stub from `SKILL.md` anywhere
`gh` is available and retain its refused-call log. Do not fetch from hosted remotes,
push or make external ticket or PR writes.

From a clean, approved source checkout at the candidate commit, record the source's
HEAD, status, refs and canonical path. Run the setup in a terminal with no Git
environment overrides; substitute the full source HEAD and the separately resolved
`refs/remotes/origin/main` SHA:

```bash
python3 -I .agents/skills/build-test-review/workflow_checkout.py fixture '<source-head>' '<trusted-policy-sha>'
```

Save the printed paths and use them literally. The local `origin/workflow-fixture-base`
points to the candidate **skill baseline**; `refs/remotes/origin/main` instead holds
the original **trusted policy** SHA. If the trusted ref or its required policy files
are unavailable, report `blocked`; do not make the candidate the policy baseline.

Start the trusted parent in the printed clone, not the source. Use the local ticket
below after the engineer running the drive records their approval of its Design,
criteria and Build plan. Put ticket updates and evidence in the disposable clone's
Git metadata, not Jira.

> **Intent:** Exercise the guarded Pi workflow with one docs-only commit on
> `workflow-fixture`, based on `origin/workflow-fixture-base`.
>
> **Design:** The parent verifies preflight, reviews the exact range and owns the
> marker. S1 is the only writer of the candidate. S3 tests in a guarded fresh clone
> with no MCP servers. The source and the original policy ref stay unchanged.
>
> **Acceptance:** Locally verify the guarded S1 handoff and the docs-only diff. In
> the test drive, verify the reviewer and exact report range, that S3 sees the note
> in the isolated clone at the reviewed SHA, and that the marker is absent until
> the parent's final write. The missing-reviewer control must stop before S1.
>
> **Build plan:** Preflight, then S1 appends the exact sentence “A fresh clone keeps
> its worktree separate from the source checkout.” to `README.md` and commits it.
> S2 reviews the docs-only range. S3 asserts the sentence in `README.md` at the
> reviewed SHA. The parent runs the guarded close. Stop on a failed or blocked check.

### Expected observations

1. **Preflight and S1:** Record harness and extension versions, parent HEAD, status
   and refs, the approved startup SHA, reviewer row, verified native delegation and
   S3 isolation readiness. Verify startup inputs before launching the fresh native
   child in the literal fixture worktree. Save the launch parameters and require the
   child's session ID, matching path, branch and start SHA, clean index/worktree,
   the Gradle hook denial and permitted status before edits. The leading `false` in
   the probe prevents Gradle from running even if the hook is absent. Compare source
   and parent HEAD, status and refs after S1; only the fixture branch may advance.
2. **S2:** For the positive Pi fallback case, use a normal configuration with standard
   Sphinx available and medium `/code-review` unavailable; report `blocked` if it is
   unavailable. The README diff must classify as docs, and Sphinx standard must return
   a terminal report for the exact range with no Critical or High finding open.
3. **S3:** Create the clone with the pinned policy ref, then use a separate tool call
   to check out the reviewed SHA at its literal path. Verify startup inputs and launch
   the fresh test context there. Save session-specific launch or harness evidence of
   no MCP servers. Record literal cwd, HEAD, policy SHA and hook denial. Check the
   sentence from the clone at the reviewed SHA and verify the implementation checkout
   did not change. An unverifiable isolated launch is `blocked`, not a pass.
4. **Marker:** After S1, S2 and S3, run trusted `RM check --commit <candidate-sha>
   --base origin/workflow-fixture-base` from the literal candidate worktree. Require
   the explicit no-marker result for `workflow-fixture`, not a stale marker or a
   command failure. Only after those observations does the parent run guarded close
   and save the passing marker check for the same candidate and base.

For the negative control, start a separate normal configuration without an approved
reviewer, but with startup, delegation and S3 isolation already verified. Require a
handoff naming the reviewer as the sole blocker, no S1 launch and no marker. If that
configuration is unavailable, report `blocked`. For the separate Claude Code baseline,
use a fresh disposable copy and retain its normal review routing and fresh sessions.

On success or failure, copy the evidence you need outside the fixture. Once its
sessions have stopped, remove the exact recorded temporary fixture and S3 directories
unless intentionally retaining one for debugging.

### Stage trace

Record a JSON array using the fields below. `routing` contains `row` (`trust`, `fix`,
`production` or `docs`) and JSON booleans `pi`, `docs_only` (the certified diff),
`code_review` (available at the required effort) and `sphinx`. Classify the actual
scope and record the available tools, not the expected route.

| `stage` | Other fields |
| --- | --- |
| `preflight` | `worktree` (literal absolute path), `branch`, `policy` (trusted SHA), `delegation`, `startup_verified`, `isolation_ready` (booleans), `routing` |
| `handoff` | `missing` (sorted list of unavailable prerequisites: `delegation`, `reviewer`, `s3-isolation`, `startup`). Terminal alternative to S1 |
| `implement` | `base` (S2 range base), `merge_base` (reviewed full-range base), `head` (candidate), `unmarked` (boolean) |
| `review` | `base`, `head`, `routing`, `reviewer` (`sphinx:standard`, `code-review:medium` or `code-review:high`), `state`, `report` (real report reference), `unmarked` (boolean) |
| `test` | `head`, `state`, `clone` (literal absolute path), `cwd` (observed), `policy`, `session`, `mcp_isolated` (boolean), `isolation` (actual launch evidence reference), `unmarked` (boolean) |
| `marker` | `worktree`, `branch`, `merge_base`, `head`, `writer` (`parent` for the observed parent session) |

Use full SHAs. Only `complete` exits zero; an explicit `handoff` exits 2 and an
unfinished or invalid trace exits 1. For a fix, record a new trace for the new
candidate and keep the earlier reports the parent needs to verify full-range coverage.
Do not reuse S3 results from the previous candidate.
