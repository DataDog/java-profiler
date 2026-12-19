<!-- Copyright 2026, Datadog, Inc. -->

# PR Conventions Gate

Every pull request in this repository must carry a complete PR description: the
template sections, a Human review assessment under Additional Notes, and a
`human_review:*` label that agrees with the assessment. Two enforcers check the same
rules from one validator, so the local gate and CI cannot drift apart.

- Validator: `.github/scripts/check_pr_conventions.py`
- CI: the `PR conventions` workflow (`.github/workflows/pr-conventions.yml`)
- Local gate: the `require-fresh-review` hook, run by Claude Code from
  `.claude/hooks/require-fresh-review.py` and, through the adapter
  `.pi/extensions/require-fresh-review.ts`, by Pi (see
  [Review markers](../../utils/README.md#review))

## What is checked

- Every template section in `.github/PULL_REQUEST_TEMPLATE.md` is present and
  non-empty. Text inside HTML comments and fenced blocks does not count; fenced
  examples inside a comment do not hide the sections after the comment.
- Additional Notes carries a Human review assessment: a `human_review:*` mention with
  a reason, or a level word (required, recommended, not needed) with a reason. A
  mention without a reason is not an assessment.
- The assessment agrees with the PR labels: `required` or `mandatory` needs
  `human_review:mandatory`, `recommended` needs `human_review:recommended`,
  `not needed` needs no label.
- The security checklist has at least one box checked.
- A `JIRA-XXXX` placeholder fails unless it sits on the template's own Jira line
  outside a fenced block.
- A change to the description or labels must land in one `gh pr edit` call, so the
  assessment and its label never disagree in the final state. GitHub delivers the edit
  and each label change as separate events; the event between a body edit and its
  matching label swap runs this workflow on the mismatched snapshot and fails the head
  check once. The final event's run clears it, and no validator can see the
  intermediate state.

## Where it runs

- **CI** runs on `opened`, `edited`, `reopened`, `synchronize`, `labeled` and
  `unlabeled`. The validator script is loaded from `refs/heads/main`, so a PR cannot
  soften the check by editing its own copy. When `main` does not have the script yet
  (a new gate before its first merge), the workflow checks out the PR head and runs
  the script from there, so a gate is live from its first PR.
- **The local hook** gates `gh pr create`, `gh pr ready` and `gh pr edit` that touch
  the description or a `human_review:*` label. The hook loads the validator, the ticket checker and
  the review-marker script from `refs/remotes/origin/main` with `python3 -I`, so an
  untrusted checkout cannot change what the gate runs. A command the hook cannot parse
  passes; CI checks the result. A PR the hook cannot resolve is blocked instead,
  because a silent pass would land the edit unjudged.

## Exemptions

Bot accounts, fork pull requests and repositories outside `DataDog/java-profiler` are
exempt: a fork contributor cannot set upstream labels, and their PRs carry no repo
policy. At `gh pr create` the hook treats a checkout whose `origin` names another
repository as a fork checkout and skips the conventions check; CI exempts the same
PRs through the `PR_IS_FORK` event flag.

## What the gate does not check

The measured-numbers, tone and structure rules of the `pr-writing` skill stay
advisory. The gate checks the mechanical subset only.

The hook's redirect guard recognizes the common shapes where a redirect target
runs a command substitution; exotic shell spellings (wrapper redirects, quoted
targets with embedded spaces, here-document bodies) are outside its reach.
The guard is a local safeguard only — CI has no counterpart, since CI judges
the PR state, not the commands a local session runs.
