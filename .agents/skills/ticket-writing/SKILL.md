---
name: ticket-writing
description: Conventions for java-profiler Jira tickets in the PROF project, covering how to create a ticket or sub-task, write its Intent, record decisions and evidence, and move its status. Use before creating or editing a Jira ticket or posting a ticket comment, and whenever work on a ticket starts, a PR opens or merges, or its evidence is complete.
---

# Ticket writing

The ticket is the system of record: anyone must be able to pick the work up from it
without the conversation. The phases are in `doc/WorkTracking.md`; this skill covers how
the ticket carries them.

The `pr-writing` skill's style rules apply to every ticket text and comment.

## Creating a ticket

- **Shape.** Fit the layout to the size of the work, by judgment. A small change may
  keep its Intent, Design, acceptance criteria and evidence in one ticket with one PR.
  A large one may use a parent ticket for the problem and direction, with sub-tickets
  for parts that can be delivered and verified separately. Each sub-ticket records its
  own work as described in [Where to record work](../../../doc/WorkTracking.md#where-to-record-work).
  Epics are for program-level work, not for one change.
- **Component.** `library-java` for java-profiler work; `openjdk` for upstream OpenJDK
  work.
- **Assignee.** Always set it explicitly. Without one, Jira assigns the component
  default, which is another engineer.
- **Status.** A new ticket starts in Committed. Check the status after creating it.
- **Dedupe first.** Search for an existing ticket on the same problem, and link related
  tickets instead of restating them.

## The description

- **Header line.** Phase, size (S/M/L) with one sentence on why, the parent if any,
  and the pattern or previous step it follows.
- **Intent.** What and why, scoped to this ticket, with the owner and the observable
  outcome. Never the how.
- **Out of scope.** Name what this ticket deliberately leaves out, and where it goes.
- **Findings.** Facts from the investigation that shape the scope, each checkable
  against the code.
- **Decisions.** Each decision the engineer must make is listed separately and, once
  made, recorded with who made it and the date.
- Design, acceptance criteria and the Build plan follow the `work-planning` skill.
- Keep the description current: it holds the latest accepted state. History goes in
  comments.

## Comments

- **Sign-off.** When the engineer accepts the intent, a design or a plan, post a comment
  that names who accepted what, and the date.
- **Evidence.** Report every check in a table: criterion, state, observed result. Name
  what produced it: the candidate commit and the configuration (build type, platform,
  harness and version); for a production check, the deployed revision, environment and
  observation window. Put the interpretation in its own paragraph, after the table.
- **Independent acceptance-evidence check.** In the ticket comment, record the
  verifier's name or session ID, the exact candidate commit, and the outcome.
- **After the candidate changes,** re-run each check on the new candidate before you
  report it as passed, or record that its result
  [carries forward](../../../doc/WorkTracking.md#carry-forward). Until then, report the
  check as `inconclusive` (a stale result under that rule), or as `blocked` if it was
  `blocked`, and name the earlier commit and its result.
- **Recovery.** Record the results of recovery from a failed production check in a
  comment labeled `Recovery`. They are evidence only for a criterion that tests
  recovery, on the exact candidate. On the same-candidate path, a re-land of a
  reverted change is the same candidate when it applies the same diff, with no conflict
  resolution or added changes. Record the re-land commit. Any other re-land is a
  replacement candidate. See [Deploy](../../../doc/WorkTracking.md#deploy--ship-and-verify-in-production).
- **Links, not bare names.** Every commit, PR and branch is a link. A link to an
  unpushed commit does not resolve, so push first, or add the links after the push.
- **No line numbers.** Refer to files and symbols; line numbers go stale.

## Status follows the work

| Status | When |
| --- | --- |
| Committed | Intent recorded; no work started |
| In Progress | From the start of Design through Build and Test |
| In Review | Every planned PR is open and review is requested, after the pre-PR review gate |
| Blocked | A dependency outside the assignee's control, such as another team or an external decision, stops all work |
| Done | Every acceptance criterion has recorded passing evidence, including any `production-check` criteria |
| Won't Fix | The team will not address the ticket, or the engineer withdrew the change after a failed production check; record why. For a withdrawn change, keep the ticket In Review and set or clear `fixVersion` as [Deploy](../../../doc/WorkTracking.md#deploy--ship-and-verify-in-production) step 3 describes |

- Move the status in the same session as the event that causes it, and say so in the
  comment.
- While a planned PR is still to be written, the ticket stays In Progress, even if
  earlier PRs, such as the first of a stack, are already in review.
- Waiting for the engineer's sign-off on a design or a decision is not Blocked.
- A blocked part, with other parts still moving, is recorded in a comment; the status
  does not change.
- A parent ticket is In Progress while any of its child tickets is. It is Done when
  every child is Done or Won't Fix and every criterion on the parent has passing
  evidence. It also needs delivered work with passing evidence: a Done child, or a
  parent criterion that verifies new work on the parent. Move the parent to Won't Fix
  when every child is Won't Fix and no parent criterion verifies new work on the
  parent. When the team no longer pursues the outcome, move each open child with no
  merged change to Won't Fix with the reason. A child with a merged change completes
  its production checks, or the engineer withdraws it as Deploy step 3 describes. Then
  move the parent to Won't Fix.
- A merged PR with production checks still pending stays In Review. Its comment lists
  the pending checks. Merging alone is never Done.
- When an artifact change merges, record the intended version as described in
  [Release tracking](../../../doc/WorkTracking.md#release-tracking).
- Before Done, post a closing comment that maps every criterion to its passing evidence.
