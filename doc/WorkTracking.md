<!-- Copyright 2026, Datadog, Inc. -->

# Work Tracking

Work runs in four phases: Intent → Design → Build and Test → Deploy. The ticket
is the system of record for decisions, approvals and evidence. Scale the work in
each phase to the size and risk of the change. A small fix can fit in a ticket
and one PR.

This page adapts the Datadog AI Native SDLC Playbook for java-profiler. Find it
by title with the Atlassian Confluence tools. [AGENTS.md](../AGENTS.md) states the
invariants that apply throughout. The `ticket-writing` and `work-planning` skills
in [.agents/skills/](../.agents/skills/) cover how to record the work.

## Where to record work

Keep Intent, Design and the Build plan in the ticket. Prefer sub-tickets for
parts that can be delivered and verified independently.

If the engineer decides that the Design or Build plan needs a separate document
for review, put it in Confluence and link to it from the ticket without copying
it. If reviewers cannot access Confluence, keep the document in the ticket.

Keep acceptance criteria, approvals and evidence on the ticket in either case.

## Intent — problem and outcome

Start from a request, support thread, customer report, incident or improvement
opportunity. Check the source discussion, relevant code, documentation and
telemetry. Search for duplicates and add new evidence to an existing ticket
where it fits.

Record the originator, source links, affected users or systems, current behavior,
intended outcome, scope, constraints, open questions and initial size. Use
[CODEOWNERS](../.github/CODEOWNERS) to route the work. Flag uncertain ownership or
missing context for triage. The team owns priorities.

Move routine changes in your team's area to Design once the ticket meets the
readiness criteria below. If a change affects product direction, a shared
interface, or another team, get agreement from the relevant owners and record
it on the ticket before moving to Design.

Once manual intake works reliably, teams can automate steps such as collecting
context, checking for duplicates, and routing tickets. Use the same readiness
criteria and send unresolved decisions to the relevant owner.

**Ready for Design:** a named owner, a clear problem and outcome, defined scope,
enough evidence to investigate, and any required alignment recorded. Questions
that Design can answer may stay open if the ticket names them.

## Design — proposed solution

The design records the chosen approach, what must stay true, and what counts as
success. The build plan defines the PR scope and order, and maps acceptance
criteria to checks.

Inspect the affected code and its dependencies. Check whether an existing tool,
service, or library can meet the need. Propose an approach and explain material
alternatives and trade-offs.

Record what must hold, such as isolation, compatibility, correctness and
performance, and how the change rolls out. Record the recovery steps for a failed
production check and name their owner. Specify a corrective action when
rollback is not available. Use targeted experiments for uncertain assumptions.

Confirm the initial size when the change enters Design. Use the highest size
that applies and record any size change during Design.

| Size | When it applies |
| --- | --- |
| S | Easy to reverse, touches no critical area and needs no alignment with other owners. |
| M | Touches a critical area or is hard to reverse. |
| L | Requires alignment with other owners. |

**Critical areas.** The engineer steers decisions and identifies required human
reviews for changes in these areas:

- **Public API and consumer contracts:** public Java or JNI APIs and behavior
  that consumers such as `dd-trace-java` rely on.
- **Security, trust boundaries, and release controls:** repository access,
  merge or review gate policies, `.github/CODEOWNERS` sensitive paths (enforced
  by `codeowner-review/head`), hook trust boundaries, release publishing or
  signing, and credential or secret handling.
- **Signal-reachable and unsafe native internals:** signal-handler paths,
  `SafeAccess` crash-protection windows, GOT or library patching, lock-free or
  atomic concurrency, and allocator or JVMTI hook lifecycle (see the Critical
  Invariants in `ddprof-lib/src/main/cpp/AGENTS.md`).
- **JFR wire schema:** event or constant-pool changes that alter fields, types,
  units, or wire encoding read by downstream parsers.
- **New runtime or build dependencies.**

### Human review tiers

Critical areas — including `.github/CODEOWNERS` sensitive paths enforced by
`codeowner-review/head` — are a mandatory floor and always take precedence.
Outside critical areas, classify every PR at the **lowest** tier that matches
its risk. Do not escalate merely because a change is AI-assisted, native, or
touches CI or tests.

| Tier | Label | Meaning | Applies when |
| --- | --- | --- | --- |
| Peer mandatory | `human_review:mandatory` | Teammate review is required before merge. | Touches a critical area above (including sensitive `.github/CODEOWNERS` paths), or introduces a hard-to-reverse architectural change. |
| Peer recommended | `human_review:recommended` | Teammate review is helpful, not a hard blocker. | Non-trivial design trade-offs or accepted user-visible costs, cross-repo coupling, material `AGENTS.md` or team-process changes, or non-gate CI/build changes (such as multi-cell test matrices). |
| Author self-review | `human_review:author` | No teammate needed; the author walks the diff line-by-line before merge. Static assessment label. | Non-trivial self-contained changes outside critical areas: routine bug fixes, refactors, test or benchmark logic with timing or assertion subtleties, or developer scripts with non-obvious edge cases. |
| None | *(no label)* | CI and pre-PR agentic review suffice. | Mechanical or low-risk changes outside critical areas: quarantine toggles, version or pin bumps, lint or formatting fixes, comment or doc edits, minor rule tweaks, straightforward hermetic tests outside `.github/CODEOWNERS` sensitive paths. |

The three assessment labels are mutually exclusive.

**Waiving recommended review.** When the author walks a `human_review:recommended`
diff line-by-line and considers that pass sufficient to merge without a teammate,
the author may add `human_review:waived` alongside `human_review:recommended`
(never replacing it) and leave a brief PR comment naming the reviewed head SHA.
If material commits are pushed after waiving, re-review (updating the comment)
or remove `human_review:waived`. Only humans may set `human_review:waived`;
agents never add or remove it. Only `human_review:recommended` may be waived.

**Enforcement.** `.github/workflows/pr-human-review-labels.yml`
(`check-human-review-labels`) fetches the PR's live labels and waiver event
history on each `pull_request` run. It fails on mutually exclusive or unknown
`human_review:*` labels, on `human_review:waived` paired with
`human_review:mandatory` / `human_review:author` / no assessment label, and on
any active `human_review:waived` whose latest application did not come from a
human `User` actor. The workflow publishes a PR-head check (compatible with
PR-status rulesets and queues that evaluate PR checks; it does not handle
GitHub's native `merge_group` event, so do not register it in GitHub's native
merge queue without adding `merge_group` support). It blocks merges once
registered as a required check in the repository ruleset or PR-based merge
queue. Outside `.github/CODEOWNERS` sensitive paths (`codeowner-review/head`),
teammate approval on `human_review:mandatory` PRs, waiver freshness across
pushes, and the no-waiver rule for non-bot user-token agents are team and agent
policy — not verified by `check-human-review-labels`.

Write acceptance criteria before implementation. State what must change and what
must stay true, using representative inputs or workloads, expected results and
any relevant baseline or threshold. Tag each criterion `local`, `test-drive`, or
`production-check`. Name the signal and observation window for production checks;
they stay pending until deployment.

**Ready for Build and Test:** the engineer accepts the approach and criteria,
verification is feasible, and blocking decisions and alignment are resolved.
Record required reviews on the ticket.

## Build and Test — do it and prove it

### Plan before editing

Start in plan mode. Inspect the repository but do not edit implementation files
while the plan is under review. The plan names the affected parts, sequence,
dependencies and risks. Map each acceptance criterion to a concrete check and
expected result. Include enough detail for someone else to carry out the plan.

Implement within scope after the engineer accepts the plan. Return to the
engineer when a material assumption or decision changes. Update the plan and
record why the work departs from it. Link to the ticket from the PR.

### Agent configuration and guardrails

- `AGENTS.md` provides day-one context, including commands, verification paths
  and operating boundaries. The responsible team owns it and reviews changes
  like code. Link to details and propose concise fixes for repeated mistakes.
- Skills describe repeatable procedures: triggers, inputs, tools, expected
  evidence and when to stop or escalate. Keep repo skills in
  [`.agents/skills/`](../.agents/skills/). The Java Profiling team maintains them
  and approves changes after test runs cover realistic tasks and past failures.
  If a skill run produces evidence for a check, record the invocation and the
  skill revision's commit on the ticket.
- Instructions and skills guide. Hooks, CI and access controls enforce. Use
  fast, actionable hooks during the session and heavier checks at commit or PR
  boundaries. Test permitted and prohibited cases. Rerun representative tasks
  when the configuration, permissions, tools or models change.

### Isolate parallel work

Split only independent work. Give each full session one task, its own workspace
or worktree, and isolated runtime state. Use scoped subagents for bounded jobs
where supported. Keep coupled work in one session or sequence it explicitly.
Run only as many streams as the engineer can review and integrate well. Bound
resource use and clean up unused workspaces and deployments.

Put implementation worktrees under `.claude/worktrees/` in the main checkout.
Follow [`build-test-review`](../.agents/skills/build-test-review/SKILL.md) for
naming worktrees and starting sessions in them.

Parallel sessions inherit the starter's permissions and remain attributable to
that engineer. Identify the session, candidate and configuration in the evidence.
Re-verify the combined candidate; separate branch results do not cover it.

### Establish a baseline and iterate

For a bug fix, first run a regression check that fails for the expected reason.
For performance work, capture a baseline under the agreed workload. For new
behavior, use the Design acceptance checks. Use versioned fixtures, workloads
and seeds as applicable, so baseline and candidate start from comparable states.

Run checks throughout implementation. Exercise normal, boundary, degraded and
failure cases that apply to the change. Use an isolated test drive for behavior
that mocks cannot establish. Compare relevant results and exact-instance
telemetry with the baseline. Fix the implementation, not the agreed expectation.

Record checks as `passed`, `failed`, `blocked` or `inconclusive`. Keep observed
results separate from interpretation. Record unsupported verification as a gap;
affected checks stay `blocked` or `inconclusive`. Missing evidence is `blocked` or
`inconclusive`, never a pass.

<a id="carry-forward"></a>**Carry forward.** A check's result at an earlier
commit can carry forward to a follow-up commit only if every input of the check
other than this repository's production code is the same at both commits. These
inputs include its test code, fixtures, workload, harness scripts and flags, the
build configuration and toolchain, and every version that it resolves at run
time, such as the agent snapshot or the JDK. Identify each input from outside
this repository by a content hash or an immutable coordinate, such as a full JDK
build version or a resolved release version. If the identity of an input at the
follow-up commit cannot be shown, the result does not carry forward. Examples
are an unpinned snapshot, a "latest" download, or a value that only a run of the
check resolves. The run environment, such as the host, kernel or container
image, must match the environment recorded for the earlier run. The result then
carries forward in two cases:

- **Same artifact.** Every artifact built from this repository that the check
  loads is byte-identical at both commits. Record the sha256 values at both
  commits. The artifacts are per check: the stripped release library and the
  profiler's compiled class files for benchmarks and dd-trace integration, the
  gtest binary for a gtest. The dd-trace integration check carries forward only
  with a pinned agent snapshot, not with the default floating snapshot. Compare
  the class files, not the jar. Build both in the same directory, because the
  library embeds absolute source paths. A mismatch only means no carry-over.
- **Off the checked path.** The diff between the commits does not touch code
  that the check exercises.

Record each carry-over beside the evidence: the earlier commit, the diff range,
the case, the reason, the identities of the inputs from outside this repository
and the run environment. The engineer can veto a carry-over; the check then
reruns. A carried-forward result is current for the new candidate. Review
verdicts follow the `pre-pr-review` skill, not this rule.

An earlier `blocked` result stays `blocked`. Any other earlier result that does
not carry forward is stale until the check reruns on the new candidate. Report a
stale result as `inconclusive`, with the earlier commit and its result, and never
as passed. A stale result does not stop the work.

Once the required pre-deployment checks have passing results, the agent session
that coordinated Build and Test launches a fresh verifier if supported. Pass the
acceptance criteria, exact commit or build, and evidence links, not the prior conversation.

The verifier confirms that the results cover every required check and apply to
that exact commit or build, directly or through a recorded
[carry-over](#carry-forward).

If a fresh verifier is unavailable or cannot complete the check, the engineer
who drove the work can verify if they did not implement it. Steering the agent
is not implementation. If the engineer implemented it, ask a teammate who did not.

Record the verifier's conclusion on the ticket.

Rerunning every local check is not required. A code-review verdict or test-drive
result alone does not confirm coverage of the required checks.

**Ready for Deploy:** the ticket has all of the following:

- Passing results for all required pre-deployment checks on the exact candidate,
  run on it or [carried forward](#carry-forward) to it, with confirmation from
  the independent verifier.
- The exact build and configuration, mock and fixture versions, observed results
  and limitations.
- The accepted Build plan (or a link to it) and a link to the PR.
- A rollout plan covering production checks, applicable flags and configuration,
  initial exposure, promotion and stop criteria, and recovery steps with a named
  owner. Specify a corrective action when rollback is not available.

### PR handoff recovery

A babysitter handoff is not evidence that a fix landed. The session's driver records
which commit it intends to push. It records the landing before it posts fix replies.
The driver checks the PR again before a send. The Git lease protects the branch tip,
not the PR state after that check.

If interrupted, use the [driver's recovery rules](../utils/README.md#babysit-prpy);
local `HEAD` alone does not establish what reached the PR.

### Verification substrate

- **Local execution:** use the documented commands in the
  [Testing Guide](building/TestingGuide.md#local-development). Run independent
  baseline and candidate copies with isolated configuration and mutable state.
  Make startup, reset and cleanup repeatable.
- **Mocks:** version them with the contracts they represent. State which behavior
  and failures they model and where they differ. Check those assumptions against
  real dependencies and provision isolated state before running the workload.
- **Test drives:** use container runs or, when applicable, an on-demand Datadog
  test environment. Target the exact candidate with representative traffic or a
  workload. Verify isolation of traffic, state and downstream effects. Bound
  resource use and make readiness, reset and teardown callable.
- **Telemetry:** query by instance, version, environment, cohort and time window
  as applicable. Insufficient traffic or telemetry leaves the check inconclusive.
- **Tools and context:** document the CLIs, APIs or MCP tools that agents can use
  under existing permissions. Keep architecture, contracts, ownership and
  examples versioned and discoverable. Record any required verification that
  agents cannot run as a gap.

## Deploy — ship and verify in production

1. **Review and merge.** Run agentic review, address findings, and obtain the
   required human approvals. Rerun checks after fixes, except results that
   [carry forward](#carry-forward). Use merge queue automation
   where available. Existing production-change and review rules still apply.
2. **Ship and verify.** After merge, follow the row below for the kind of change.
   Record the result and link to the evidence on the ticket. For a library
   artifact change, follow [Release tracking](#release-tracking).
3. **Recover.** If a production check fails, the assignee coordinates the stop
   and recovery steps with the owner named in the rollout plan. Record recovery
   results in a ticket comment labeled `Recovery`. Recovery results are
   evidence only for an acceptance criterion that tests recovery, on the exact
   candidate. They do not verify the failed check or any other criterion.

   The engineer chooses one path and records the decision on the ticket:

   - **Same candidate:** use this path only when the failure did not come from
     the change. The engineer first records evidence of that, such as a link to
     an infrastructure outage. Rerun the affected production checks. Use the
     signal that the
     [production verification table](#production-verification-for-a-library)
     names for the change kind. A re-land merges a reverted change again. It
     is the same candidate when it applies the same diff, with no conflict
     resolution or added changes. Record the re-land commit. Any other re-land
     is a replacement candidate.
   - **Replacement candidate:** the candidate meets **Ready for Deploy** again,
     including the independent verifier. It then goes through steps 1 and 2.
     It needs fresh passing evidence for every acceptance criterion.
   - **Withdrawn:** record why on the ticket. For a library artifact change,
     keep the ticket In Review until a published release from `main` contains
     the revert or the forward fix. If the change was backported to release
     branches, also wait until the correction is merged on each such branch.
     If a published patch release on a branch already contains the backport,
     also wait for a published patch release on that branch that contains the
     correction. If a published release contains the change, keep
     `fixVersion` and add each published patch version that contains it.
     Record each corrective commit and the first release that contains it.
     Otherwise clear `fixVersion`. Then move the ticket to Won't Fix, not
     Done. Track any separate corrective work in a linked Intent ticket.

   Run each recheck on a release, run, or session that includes the candidate,
   under the agreed check conditions.
4. **Close.** Clean up temporary flags, code and validation resources. The
   engineer closes the ticket once every acceptance criterion is verified,
   including any `production-check` criteria. A withdrawn change ends in
   Won't Fix (step 3). File new findings as new Intent
   tickets linked to the original change. Do not reopen closed tickets to absorb
   new findings.

### Production verification for a library

| Change kind | Production verification |
| --- | --- |
| Ships in the library artifact | The [release train](building/ReleaseTrain.md) publishes the release containing the change to Maven Central. Verification completes when that release's dd-trace-java dependency bump PR merges with green CI, including profiling integration tests. When the bump is skipped because the release is older than dd-trace-java's pin, verify on publication instead: confirm the change is present in the published release and record the skip warning on the ticket. Track customer telemetry at release level, not per ticket. |
| Repository machinery (CI, hooks, release automation, `utils/` scripts) | Verify the machinery's next real run on `main` after merge. After recovery, use a later real run on `main` that includes the candidate or its same-candidate re-land. |
| Agent configuration (`AGENTS.md`, skills) | The assignee verifies the changed rule on `main` in a fresh agent session with normal harness settings. The session must do real tracked work on another ticket that exercises the rule. Leave the check pending until such a session occurs. If no other ticket exercises the rule within 4 weeks after merge, the assignee links an open ticket whose work will exercise the rule, or files one. When the rule applies only on a rare or failure path, such as a failed production check, the engineer may accept a test drive instead of real tracked work. The test drive is a fresh agent session on `main` that exercises the rule. The engineer may accept it at any time after merge and records that decision on the original ticket. If verification is still pending 4 weeks after the ticket is linked or filed, the engineer decides whether the criterion stays pending or changes, and records the decision on the original ticket. Record the result and session on the original ticket. |
| Docs only, with no operational effect | No `production-check` criteria by default. |

If more than one kind applies, use the strictest verification that applies.
Every agreed acceptance criterion still needs passing evidence.

### Release tracking

The assignee tracks the artifact check for their ticket:

1. **When the profiler PR merges:** Set Jira `fixVersion` to the intended
   release. A skipped train alone does not change the target version.
2. **When the release is published:** Confirm that it contains the change.
   Correct `fixVersion` if the version differs. Follow the matching dd-trace-java
   bump PR, if one opens.
3. **When the bump PR merges with green CI:** Link it on the ticket and mark the
   artifact check as passed. When the bump is skipped because the release is older
   than dd-trace-java's pin, record the skip warning and mark the artifact check as
   passed on the confirmed publication. A change that must also reach the newer pin
   is filed as a new Intent ticket linked to the original change. Close the
   ticket only when every acceptance criterion has passing evidence.

This optional Jira filter shows tickets with an assigned release version,
including published versions:

```jql
project = PROF AND component = "library-java" AND status = "In Review"
  AND fixVersion IS NOT EMPTY ORDER BY fixVersion ASC
```

The filter is a shortlist, not a batch to process or close. Check the linked PR
and recorded checks to see whether a ticket is waiting on the artifact check.

### Ticket status

The phases describe the work; Jira status describes where the ticket stands.

| Status | When it applies |
| --- | --- |
| Committed | Intent is recorded; work has not started. |
| In Progress | Starts at Design and continues through Build and Test, until every planned PR is open and review is requested. Waiting for engineer sign-off alone does not block the ticket. |
| In Review | Every planned PR is open and review is requested after the pre-PR gate. After merge, keep this status while production checks are pending. |
| Blocked | An external dependency outside the assignee's control stops all work. If only part is blocked, record it without changing status. |
| Done | Every acceptance criterion has recorded passing evidence, including any required production checks. Merge alone does not qualify. |
| Won't Fix | The team will not address the ticket, or the engineer withdrew the change after a failed production check. Record why on the ticket. For a withdrawn change, keep the ticket In Review and set or clear `fixVersion` as [Deploy](#deploy--ship-and-verify-in-production) step 3 describes. |

## Gaps

- No shared agent-configuration regression suite covers representative tasks
  and past failures across models, instructions, skills, hooks, permissions and
  tools. Use targeted runs for the change; do not treat them as suite coverage.
- No shared phase metrics track speed and human effort alongside rework and
  escaped defects. Comparable baselines and consistent windows are needed
  before setting targets.
- `build-test-review` does not include the [independent evidence check](#establish-a-baseline-and-iterate).
  Run that check separately, even when all required checks are local.
- Jira does not track the pending artifact check in a queryable field. Release
  automation does not yet post Maven publication and green bump PR evidence on
  matching tickets.
