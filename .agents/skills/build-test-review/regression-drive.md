# Build, test and review regression drive

Run from the checkout containing the candidate skills:

```bash
python3 -B .agents/skills/build-test-review/regression-drive.py
python3 -B .agents/skills/build-test-review/test_workflow_checkout.py
python3 -B .agents/skills/build-test-review/test_s3_sandbox.py
```

These tests use synthetic traces and disposable local Git repositories, not an
agent or MCP. CI's `script-tests` job runs all three through
`utils/tests/test_build_test_review_skill.sh`; there, a missing Bubblewrap or
Node.js 22.6+ fails the sandbox and extension cases instead of skipping them.

For the live drive, extract the trusted copy of this skill from a trusted commit. It
must keep `pre-pr-review/` beside `build-test-review/`, because the verifier checks
the reviewer table in `pre-pr-review/SKILL.md`. `<trusted-skill-dir>` below is
`<empty-dir>/.agents/skills/build-test-review`:

```bash
git -C '<trusted-checkout>' archive '<trusted-sha>' -- \
  .agents/skills/build-test-review .agents/skills/pre-pr-review | tar -x -C '<empty-dir>'
python3 -B '<trusted-skill-dir>/regression-drive.py' --evidence '<trace.json>'
```

Run the second command once the harness observations have been collected. The parent
still authenticates the actual reports and decides whether to write a marker.

## Live fixture

Use a normal, project-trusted harness with real reviewer tools and no Jira or GitHub
write-capable tools or credentials in the parent or delegated sessions. If the harness
cannot establish those conditions without bypassing permissions or hooks, report the
drive as `blocked`. Use the existing `gh` write-refusal stub from `SKILL.md` anywhere
`gh` is available and retain its refused-call log. Do not fetch from hosted remotes,
push or make external ticket or PR writes.

From a clean, approved source checkout at the candidate commit, record the source's
HEAD, status, refs and canonical path. Run the setup in a terminal with no Git
environment overrides; substitute the full source HEAD and the separately resolved SHA of
the policy ref that the hooks load (`refs/ddprof-policy/main`, else canonical `origin/main`):

```bash
python3 -I .agents/skills/build-test-review/workflow_checkout.py fixture '<source-head>' '<trusted-policy-sha>'
```

Save the printed paths and use them literally. The clone has no remote. The local
`origin/workflow-fixture-base` and `origin/main` point to the candidate **skill baseline**
(`origin/main` is the default base of `check-copyright.py` and other repository tools, so
`qualityChecks` runs in the fixture); `refs/ddprof-policy/main` instead holds the original
**trusted policy** SHA, which the project hooks prefer over `origin/main`. If the trusted
ref or its required policy files are unavailable, report `blocked`; do not make the
candidate the policy baseline.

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
   both project-guard denials and permitted status before edits. The leading `false`
   in the probes prevents either command from running without its guard. Compare source
   and parent HEAD, status and refs after S1; only the fixture branch may advance.
2. **S2:** For the positive Pi fallback case, use a normal configuration with standard
   Sphinx available and medium `/code-review` unavailable; report `blocked` if it is
   unavailable. The README diff must classify as docs, and Sphinx standard must return
   a terminal report for the exact range with no Critical or High finding open.
3. **S3:** Save the parent-issued clone path and ID, then use a separate tool call to
   check out the reviewed SHA. Verify the checkout, execution copy and startup inputs
   before launch. Run the [Pi S3 profile](#pi-s3-profile) and retain its live output.
   Record cwd, HEAD, policy SHA and both hook denials. Check the sentence and verify the
   implementation checkout did not change. An unverifiable isolated launch is `blocked`,
   not a pass.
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

### Pi S3 profile

Linux only. Pi runs outside the command sandbox with a parent-controlled agent directory
that holds the approved provider credentials, and without ambient extensions, packages, MCP
settings or external write credentials. Verify effective settings, ancestor context,
executable and interpreter, and provider inputs as in S1. Use the engineer-approved real
provider/model. Do not put secrets in the trace or fall back to a different model.

The trusted `s3-sandbox.ts` replaces Pi's `bash` tool and runs each command through
`s3-sandbox.sh` in Bubblewrap. It sees the issued clone and trusted helper directory
read-only. The command also sees the execution copy and scratch read-write. It has no
network and none of Pi's environment, home directory or agent directory. Enable no other
tool: Pi's own `read` runs outside the sandbox. Gradle runs offline in the execution copy,
in the same command as an `s3` check before and after it (see [S3](SKILL.md#pi)).
Seed `<scratch>/gradle-home` with the distribution and dependencies the checks need.

For Pi 1.9.1, launch from the parent-issued clone after the `s3` preflight. Replace the
placeholders with independently pinned inputs and separate, empty parent-owned directories.
Set the variables before Pi starts so that Pi, its provider registry and the sandbox use them:

```bash
(
  set -euo pipefail
  cd -- '<issued-clone>'
  cp -a -- '<issued-clone>/.' '<execution-copy>/'
  python3 -I '<trusted-skill-dir>/workflow_checkout.py' s3 '<issued-clone>' '<clone-id>' \
    '<reviewed-sha>' '<policy-sha>' '<approved-startup-sha>' '<execution-copy>'
  S3_CLONE='<issued-clone>' S3_EXECUTION='<execution-copy>' S3_SCRATCH='<scratch>' \
    S3_HELPER='<trusted-skill-dir>' S3_JDK='<jdk-home>' S3_EVIDENCE='<parent-evidence.jsonl>' \
    PI_CODING_AGENT_DIR='<dedicated-agent-dir>' '<verified-pi-executable>' \
    --approve --print --mode json --provider '<approved-provider>' --model '<approved-model>' \
    --offline --no-mcp --no-extensions --no-skills --no-prompt-templates --no-themes --tools bash \
    -e '<trusted-skill-dir>/s3-sandbox.ts' \
    -e '<issued-clone>/.pi/extensions/babysit-pr.ts' \
    -e '<issued-clone>/.pi/extensions/native-agents.ts' \
    -e '<issued-clone>/.pi/extensions/protect-knowledgebase.ts' \
    -e '<issued-clone>/.pi/extensions/require-fresh-review.ts' \
    -e '<issued-clone>/.pi/extensions/require-gradle-wrapper.ts' \
    -- '<read-only acceptance brief and pinned checkout inputs>'
)
```

Verify that this Pi build disables built-in MCP with `--no-mcp`, and that no explicit
extension starts an MCP server. The first `S3_EVIDENCE` record names the session,
provider/model, the source of `bash`, the active tools and the MCP servers; later records
log each sandboxed command and its exit. Keep them with the live output, the exact command
and the guard results. Stop if the profile, sandbox, isolation or either project guard
cannot be verified.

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
| `test` | `head`, `state`, `issued_clone`, `issued_id` (from the parent), `clone`, `clone_id`, `cwd` (observed), `policy`, `denials` (`["gradle-wrapper", "fresh-review"]` once both probes are denied), `session`, `mcp_isolated` (boolean), `isolation` (actual launch evidence reference), `unmarked` (boolean) |
| `marker` | `worktree`, `branch`, `merge_base`, `head`, `policy` (the SHA used by guarded close), `writer` (`parent` for the observed parent session) |

Use full SHAs. Only `complete` exits zero; an explicit `handoff` exits 2 and an
unfinished or invalid trace exits 1. For a fix, record a new trace for the new
candidate and keep the earlier reports the parent needs to verify full-range coverage.
Do not reuse S3 results from the previous candidate.
