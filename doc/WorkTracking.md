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

## Intent — what and why

Start from a request, support thread, customer report, incident or improvement
opportunity. Check the source discussion, relevant code, documentation and
telemetry. Search for duplicates and add new evidence to an existing ticket
where it fits.

Record the originator, source links, affected users or systems, current behavior,
intended outcome, scope, constraints, open questions and initial size. Use
[CODEOWNERS](../.github/CODEOWNERS) to route the work. Flag uncertain ownership or
missing context for triage. The team owns priorities.

An engineer can advance routine work under their existing authority. Record
alignment before advancing changes that affect product direction, shared
interfaces or another team. Repeatable intake can be automated once it works
manually; automation uses the same readiness checks and routes judgment calls
to the relevant owner.

**Ready for Design:** a named owner, a clear problem and outcome, defined scope,
enough evidence to investigate, and any required alignment recorded. Questions
that Design can answer may stay open if the ticket names them.

## Design — how

Investigate the affected code, dependencies and existing platforms. Propose an
approach and explain material alternatives and trade-offs. Record what must
hold, such as isolation, compatibility, correctness and performance, and how the
change rolls out or recovers. Use targeted experiments for uncertain assumptions.

Confirm the initial size when the change enters Design. Use the highest size
that applies and record any size change during Design.

| Size | When it applies |
| --- | --- |
| S | Easy to reverse, touches no critical area and needs no alignment with other owners. |
| M | Touches a critical area or is hard to reverse. |
| L | Requires alignment with other owners. |

**Critical areas.** The engineer steers decisions and identifies required human
reviews for changes in these areas:

- Public APIs, security controls and formal models.
- Behavior or interfaces of widely used libraries.
- Correctness- or performance-critical code.
- Database schema migrations or indexes.
- New code or runtime dependencies.

Write acceptance criteria before implementation. State what must change and what
must stay true, using representative inputs or workloads, expected results and
any relevant baseline or threshold. Tag each criterion `local`, `test-drive`, or
`production-check`. Name the signal and observation window for production checks;
they stay pending until deployment.

**Ready for Build and Test:** the engineer accepts the approach and criteria,
verification is feasible, and blocking decisions and alignment are resolved.
Record the design, criteria, approvers and review requirements in the ticket or
a linked design document or draft PR. Keep one source of truth for the design.

## Build and Test — do it and prove it

### Plan before editing

Start in plan mode. Inspect the repository but do not edit implementation files
while the plan is under review. The plan names the affected parts, sequence,
dependencies and risks. Map each acceptance criterion to a concrete check and
expected result. Keep a versioned plan or ticket-linked equivalent, with one
source of truth that someone else can execute without the planning conversation.

Implement within scope after the engineer accepts the plan. Return to the
engineer when a material assumption or decision changes. Update the plan and
record why the work departs from it. Link the accepted plan to the ticket and PR.

### Agent configuration and guardrails

- `AGENTS.md` provides day-one context, including commands, verification paths
  and operating boundaries. The responsible team owns it and reviews changes
  like code. Link to details and propose concise fixes for repeated mistakes.
- Skills describe repeatable procedures: triggers, inputs, tools, expected
  evidence and when to stop or escalate. Give each skill an owner and a source
  of truth. The owner approves changes after realistic invocations and past
  failures are exercised. If a skill invocation produces evidence for a check,
  record the invocation and the skill revision's commit on the ticket.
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
affected checks stay `blocked` or `inconclusive`. Missing evidence is not a pass.
Rerun checks on a changed candidate before reporting them as passed.

The engineer assigns a verifier who did not implement the change. A fresh agent
session can serve as the verifier if it checks that recorded results cover the
required checks and match the exact candidate. Record the result on the ticket.

Rerunning every local check is not required. A code-review verdict or test-drive
result alone does not confirm coverage of the required checks.

**Ready for Deploy:** the ticket has all of the following:

- Passing results for all required pre-deployment checks on the exact candidate,
  with confirmation from the independent verifier.
- The exact build and configuration, mock and fixture versions, observed results
  and limitations.
- Links to the PR and accepted plan, and a rollout plan covering production
  checks, applicable flags and configuration, initial exposure, promotion and
  stop criteria, and recovery actions.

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
   required human approvals. Rerun checks after fixes. Use merge queue automation
   where available. Existing production-change and review rules still apply.
2. **Deploy.** Follow the authorized release or rollout path for the change.
   Confirm the actual version, configuration and flags where applicable. Link
   the deployment and results in the ticket. Escalate unexpected differences.
3. **Verify.** Check the agreed criteria for the change kind below. Use release
   validation where available. Preserve the revision, environment, cohort and
   observation window where applicable, with the evidence and its interpretation.
4. **Recover.** Follow the rollout plan's stop and recovery steps. The agent
   investigates and the engineer reviews the correction. Rerun affected checks
   after recovery and record the result.
5. **Close.** Clean up temporary flags, code and validation resources. The
   engineer closes the ticket once every acceptance criterion is verified,
   including any `production-check` criteria. File new findings as new Intent
   tickets linked to the original change. Do not reopen closed tickets to absorb
   new findings.

### Production verification for a library

| Change kind | Production verification |
| --- | --- |
| Ships in the library artifact | The [release train](building/ReleaseTrain.md) publishes the release containing the change to Maven Central. Verification completes only when that release's dd-trace-java dependency bump PR merges with green CI, including profiling integration tests. Track customer telemetry at release level, not per ticket. |
| Repository machinery (CI, hooks, release automation, `utils/` scripts) | Verify the machinery's next real run on `main` after merge. |
| Agent configuration (`AGENTS.md`, skills) | Verify that a subsequent real agent session on another ticket follows the new rules after merge. Record the ticket and session. |
| Docs only, with no operational effect | No `production-check` criteria by default. |

If more than one kind applies, use the strictest verification that applies.
Every agreed acceptance criterion still needs passing evidence.

### Release tracking

For an artifact change, set Jira `fixVersion` at PR merge to the intended
release. Confirm which release contains the change and correct the field if the
version differs. A skipped train alone does not change the target version.

Use this Jira filter to find potential release queue entries, including released
versions:

```jql
project = PROF AND component = "library-java" AND status = "In Review"
  AND fixVersion IS NOT EMPTY ORDER BY fixVersion ASC
```

The filter is a shortlist. Check the linked PR and pending checks on each ticket.
Track only merged artifact changes whose artifact check is still pending.

When the matching bump PR merges with green CI, record the evidence and mark the
artifact check as passed on the ticket. The shortlist can still include that
ticket while other acceptance criteria are pending.

### Ticket status

The phases describe the work; Jira status describes where the ticket stands.

| Status | When it applies |
| --- | --- |
| Committed | Intent is recorded; work has not started. |
| In Progress | Starts at Design and continues through Build and Test, until every planned PR is open and review is requested. Waiting for engineer sign-off alone does not block the ticket. |
| In Review | Every planned PR is open and review is requested after the pre-PR gate. After merge, keep this status while production checks are pending. |
| Blocked | An external dependency outside the assignee's control stops all work. If only part is blocked, record it without changing status. |
| Done | Every acceptance criterion has recorded passing evidence, including any required production checks. Merge alone does not qualify. |

## Gaps

- No shared agent-configuration regression suite covers representative tasks
  and past failures across models, instructions, skills, hooks, permissions and
  tools. Use targeted runs for the change; do not treat them as suite coverage.
- No shared phase metrics track speed and human effort alongside rework and
  escaped defects. Comparable baselines and consistent windows are needed
  before setting targets.
- `build-test-review` does not assign an independent check of local acceptance
  evidence. Assign a verifier explicitly, even when all required checks are local.
- Jira does not track the pending artifact check in a queryable field. Release
  automation does not yet post Maven publication and green bump PR evidence on
  matching tickets.
