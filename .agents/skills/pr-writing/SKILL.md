---
name: pr-writing
description: Writing rules for java-profiler PR titles and descriptions, PR comments and review replies, Jira ticket comments, and git commit messages. Use before writing or editing any of these.
---

# PR, comment and commit writing

These rules apply to PR titles and descriptions, commit messages, and every comment a
session writes: PR comments, review replies, Jira work-item comments. The template rule
applies to descriptions only.

## Measured numbers

Take counts, sizes, test totals and timings from a command's output, a saved log or a
CI result for the current candidate, never from memory, and name that source. Naming
the source is not a tool-run narrative. When the candidate changes, update the numbers,
say they are from an earlier commit, or name their
[carry-over](../../../doc/WorkTracking.md#carry-forward).

## PR descriptions and comments

- **Follow the PR template strictly** (`.github/PULL_REQUEST_TEMPLATE.md`, descriptions
  only): fill in every section it defines or mark it N/A explicitly; do not invent a
  different structure.
- **Write from the actual diff.** Re-check the title and description after the scope
  changes. Describe crash or bug mechanisms only as far as the code and tests confirm.
- **Keep the description current as the branch evolves.** Whenever commits are added
  to a branch with an open PR (review fixes, a rebase replay, a scope change),
  re-verify the title and description against the new diff and update what no longer
  holds — sections, accepted costs, measured numbers, the human-review assessment and
  its label.
- **Trigger the agentic cloud review on open.** Immediately after opening a PR, post
  the comment `@datadog review` on it. One comment per PR open — do not repeat it on
  later pushes.
- **Professional typesetting and layout.** Structure the description for scanning:
  short sections with meaningful headings, bullets for enumerations, tables for
  comparisons, `code spans` for identifiers and commands, fenced blocks for code/logs.
  Keep paragraphs to 2-4 sentences; never walls of text. Bold sparingly, for key
  terms only.
- **Write concisely and to the point**, in Simplified Technical English: short
  declarative sentences, one idea per sentence, no filler, no marketing tone.
  A reviewer reads the description before the diff — optimize for that first read.
- **Explain the WHYs, not the WHATs.** Focus on non-obvious motivation and
  limitations: why this approach was chosen, what alternatives were rejected and
  why, what constraints shaped the design, what the change does NOT fix. Do not
  reiterate what the code obviously shows.
- **Flag accepted costs.** When a change deliberately alters behavior with
  user-visible impact (JFR event schema, signal volume, resident memory, suppression
  scopes) or accepts a recurring per-call or footprint cost, state the decision and
  the accepted cost explicitly and flag it for reviewer acknowledgment — never leave
  it implicit in code, a test rename, or a leftover template marker.
- **Human review** (descriptions only). Under Additional Notes, state the human-review
  tier and why, using the ticket's design assessment or the rubric in
  `doc/WorkTracking.md` (*Human review tiers*). Pick the **lowest** tier that matches
  the risk — do not escalate merely because code is AI-assisted, native, or touches CI
  or tests. Express the same assessment as one PR label: `human_review:mandatory`,
  `human_review:recommended`, `human_review:author`, or no `human_review:*` label when
  CI and pre-PR agentic review suffice (quarantine toggles, pin bumps, lint fixes,
  comment/doc edits, straightforward hermetic tests). Set the label when the PR opens
  and swap it whenever the assessment changes; the label and the Additional Notes
  statement must always agree. Never add or remove `human_review:waived` (human-only;
  valid only alongside `human_review:recommended`, never `human_review:mandatory`).
  If a PR already carries `human_review:waived` and the assessment must change away
  from `human_review:recommended`, ask the human to remove `human_review:waived`
  before swapping the assessment label. Do not add the retired `AI` or
  `AI: Author Signed-off` labels. Swap the
  label and its matching assessment edit in one `gh pr edit` call; done as separate
  GitHub events, the event between the two runs the `PR conventions` check on the
  mismatched snapshot and fails it once — the final event's run clears the head check,
  but the intermediate red is visible until then.
  The mechanical subset of this skill — the template sections, the Human review
  assessment, and the label agreement — is enforced, not advisory: the `PR conventions`
  workflow (`.github/workflows/pr-conventions.yml` running
  `.github/scripts/check_pr_conventions.py`) fails the PR, and the `require-fresh-review`
  hook blocks `gh pr create|ready|edit` that would land a violating state. Bots and fork
  PRs are exempt. The measured-numbers, tone and structure rules below stay advisory.
- **Only the final state matters.** Never include ephemeral working knowledge —
  investigation detours, dead-end hypotheses, intermediate states, tool runs,
  session history. If a detail did not survive into the final change, it does not
  belong in the description.
- The AGENTS.md **Comment budget** applies to PR descriptions too.

## Commits

- Base each commit message solely on the actual diff.
