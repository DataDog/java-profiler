# Test-writing rules

<!-- Copyright 2026, Datadog, Inc. -->

AGENTS.md ("Provide comprehensive tests", "Bug fixes need a test in the same PR")
points here for the mechanics. Every rule below is a constraint a reviewer
enforces; a test that violates one does not count as covering the behavior it
names.

## A test must fail when the behavior is removed

- Before review, remove or invert each new guard, alternative and boundary comparison.
  Check that a test for the affected outcome fails, then restore the original code.
- A memory-ordering or fence claim needs a multi-threaded or stress test: a
  single-threaded write-then-read passes with or without the fence.
- Delete a redundant test only if another test checks the same outcome on the same path.

## A stub or fake must test the code, not itself

- A stub or fake (a `gh` stub, a fake test binary) answers only the exact
  query, selector or environment the code must send, and runs the code's own
  parsing (e.g. its `--jq` expression), so a wrong target or a broken parse
  fails the test.
- A test calls the production function it covers (give it a test-visible
  declaration if needed), never a copy of that function's mechanism
  re-implemented in the test file.
- Never "fix" tests by testing constants against constants.

## Pin derived constants independently of the code under test

- Instruction-decoder opcode/mask constants are derived from the ISA encoding
  diagrams (A64: ARM ARM DDI 0487) by bit arithmetic; each match is pinned by a
  gtest using encodings obtained independently of the decoder (assembler output
  or the manual), including sibling forms the mask must accept or reject
  (e.g. STP vs STNP, CBZ vs CBNZ).

## Gate capability-dependent tests on the exact preconditions

- Use a capability probe with the test framework’s skip mechanism, such as JUnit
  `assumeTrue` or `GTEST_SKIP`. Match the native preconditions. Accepting too many
  runtimes runs the test on unsupported JVMs; accepting too few loses valid coverage.
- Tests of date- or expiry-dependent logic freeze the clock (a shim exported to
  every child process) with fixture dates on both sides of the frozen date, and
  fail fast when the freeze does not hold.
- Test harnesses and CI scripts check the setup tool's exit status and confirm the
  requested mode is active. The presence of an output file alone does not prove either.
  Fail setup if the tool reports that it fell back to a different mode.

## Coverage counts only from the build that exercises the branch

- A test compiled only under `__FAULT_INJECTION__` (`-PenableFaultInjection`)
  covers a branch only if the PR names the CI job that builds with that flag and runs
  the test. Otherwise the branch also needs a default-build test.
- Set the flag that gates a branch (e.g. `use_debug=true`) and pair each
  rejected input with an accepted one, because a result such as `count() == 0`
  holds for any early exit.
- A CI script that scans sources for declarations (e.g. gtest
  `TEST`/`TEST_F`/`TEST_P`/`GTEST_TEST`) matches every declaration macro and
  every file extension the build compiles (including `.inc`), with one hermetic
  test case per form.
- An empty or trivial state counts only if it reaches the branch under test. Manual
  runs and fuzz targets do not replace a regression test.

## Concurrent and handoff results

- Collect failures from every worker `Future` within a deadline. Report all observed
  worker failures together, and report a timeout for any worker still pending.
- Check every handoff result. If an empty poll is expected, retry within a deadline;
  report unexpected results with the round or attempt number.
- Check required JFR fields and accessors before using them, per event for streaming
  readers. Assert that the recording contains events that exercise the path under test.
- Report setup failures separately from the feature result. When a runtime counter
  reports a failure, its name must identify that cause.
