---
name: doc-writing
description: Rules for java-profiler documentation under doc/ (naming, index, style, accuracy, stale sections). Use before creating, editing, renaming or deleting a file under doc/.
---

# Documentation writing

- **Naming.** Files in `doc/` use PascalCase (e.g. `BuildSystemGuide.md`);
  `doc/README.md` is the only name that is not PascalCase. New subsystem docs go in
  `doc/architecture/` or `doc/reference/`; build docs in `doc/building/`.
- **Index.** Every doc page is indexed in `doc/README.md`. CI (`qualityChecks`)
  enforces naming and indexing; design artifacts under `docs/sphinx/`, `.sphinx/` and
  similar scratch paths must never be tracked.
- **Style.** Write the text you add or rewrite in Simplified Technical English: short
  declarative sentences, one idea per sentence. Leave the style of other text alone.
- **Current state only.** Documentation never carries transient or historical notes.
  It never claims what is not true of the code.
- **CI gates and triggers.** When documenting a CI check or merge gate, state its
  actual workflow triggers (for example, `pull_request` versus `merge_group`) and
  whether it is registered as a required check in branch rulesets. Never describe an
  unregistered or PR-only workflow as an active merge-queue blocker.
- **Numbers.** Verify each number you add or change against its source: the code, a
  reproducible measurement, or a named observation. Fix numbers your change makes stale.
- **Remove finished work.** Preserved historical sections of landed design or handover
  docs ("Suggested next steps", unverified hypotheses, open items) are rewritten or
  deleted once the work they instruct is done: never point a reader at finished work.
- **Link, do not copy.** Link to deeper sources instead of copying large documents.
- The AGENTS.md **Comment budget** and **Comments** rules apply to doc paragraphs too:
  no references to plans, phases, review reports or tickets.
- When you add, rename or remove the page of a native subsystem under
  `doc/architecture/` or `doc/reference/`, update its row in the "Architecture —
  Subsystem Index" table in `ddprof-lib/src/main/cpp/AGENTS.md`. CI checks the
  `doc/README.md` index, not that table.
