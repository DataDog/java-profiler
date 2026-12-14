# Copyright 2026, Datadog, Inc.

"""Exercise the actual inline workflow steps against local fixtures."""

import re
import subprocess
import tempfile
import unittest
from pathlib import Path

WORKFLOWS = Path(__file__).resolve().parents[2] / "workflows"


def step_script(workflow, name):
    lines = iter((WORKFLOWS / workflow).read_text().splitlines(keepends=True))
    marker = f"      - name: {name}\n"
    if marker not in lines:
        raise AssertionError(f"Missing step {name!r} in {workflow}")
    for line in lines:
        if line == "        run: |\n":
            break
        if line.strip() and not line.startswith("        "):
            raise AssertionError(f"Missing run block for {name!r} in {workflow}")
    else:
        raise AssertionError(f"Missing run block for {name!r} in {workflow}")
    body = []
    for line in lines:
        if line.strip() and not line.startswith("          "):
            break
        body.append(line[10:])
    return "".join(body)


class WorkflowShellTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.sandbox = Path(directory.name)
        self.stub_dir = self.sandbox / "bin"
        self.stub_dir.mkdir()

    def stub(self, relative_path, body):
        path = self.sandbox / relative_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(f"#!/bin/bash\nset -e\n{body}")
        path.chmod(0o700)

    def run_step(self, script, expressions=None, **env):
        expressions = expressions or {}
        script = re.sub(r"\$\{\{\s*(\S+?)\s*\}\}",
                        lambda match: expressions[match[1]], script)
        self.assertNotIn("${{", script, "Unhandled GitHub expression")
        result = subprocess.run(
            ["/bin/bash", "-e"], input=script, cwd=self.sandbox, text=True,
            env={"PATH": f"{self.stub_dir}:/usr/bin:/bin", "HOME": str(self.sandbox), **env},
            capture_output=True, timeout=10,
        )
        self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
        return result.stdout

    def test_configurations_write_outputs_to_path_with_spaces(self):
        script = step_script("ci.yml", "Compute test configurations")
        output = self.sandbox / "github outputs"
        self.run_step(script, {}, GITHUB_OUTPUT=str(output))
        self.assertEqual(output.read_text(), 'configurations=["debug"]\n')

    def test_jira_filing_publishes_key_or_warns(self):
        script = step_script("certification.yml", "File PROF ticket")
        self.stub(".github/scripts/file-jira-issue.sh", 'if [ "$JIRA_EXIT" -eq 0 ]; then\n'
                  '  echo "PROF-42"\nfi\nexit "$JIRA_EXIT"\n')
        step_summary = self.sandbox / "step summary"
        run_url = "https://example.test/actions/runs/42"
        for status in ("0", "1"):
            with self.subTest(jira_status=status):
                step_summary.write_text("")
                stdout = self.run_step(script, GITHUB_SHA="abcdef", RUN_URL=run_url,
                                       GITHUB_STEP_SUMMARY=str(step_summary), JIRA_EXIT=status)
                body = (self.sandbox / "body.txt").read_text()
                self.assertIn("Commit: abcdef\n", body)
                self.assertIn(f"Run: {run_url}\n", body)
                if status == "0":
                    self.assertEqual(stdout, "PROF-42\n")
                    self.assertEqual(step_summary.read_text(), "Filed PROF-42\n")
                else:
                    self.assertIn("::warning::Jira ticket could not be filed", stdout)
                    self.assertEqual(step_summary.read_text(), "")


class WorkflowTriggerSplitTest(unittest.TestCase):
    """Stdlib text assertions pinning the baseline/opt-in CI split: baseline CI
    must never admit label events (any re-admission restarts baseline CI on a
    label addition), each opt-in is admitted only by its own label event or the
    labels an opened/synchronize/reopened PR carries, and concurrency is isolated per
    PR and opt-in so no opt-in — and no bookkeeping label — cancels another
    run."""

    # label -> concurrency-group suffix (also the test_workflow.yml config)
    OPTINS = {"test:release": "release", "test:asan": "asan",
              "test:tsan": "tsan", "test:fuzz": "fuzz"}

    def optin_job(self, name):
        """The named opt-in job's own block, from its header to the next
        top-level key: gates, groups, `uses` and inputs are asserted inside
        it, so a predicate, group suffix or artifact suffix swapped between
        callers cannot satisfy another caller's assertions."""
        for block in re.split(r"(?m)(?=^  [\w-]+:$)", self.optin):
            if block.startswith("  %s:\n" % name):
                return block
        raise AssertionError("missing job %s in ci-opt-in.yml" % name)

    def setUp(self):
        self.ci = (WORKFLOWS / "ci.yml").read_text()
        self.optin = (WORKFLOWS / "ci-opt-in.yml").read_text()

    def test_optin_job_rejects_missing_job(self):
        with self.assertRaisesRegex(AssertionError, "missing job no-such-job"):
            self.optin_job("no-such-job")

    def test_baseline_has_no_label_trigger(self):
        self.assertIn("    types: [opened, synchronize, reopened]\n", self.ci)
        self.assertNotIn("labeled", self.ci)

    def test_baseline_matrix_is_debug_only(self):
        self.assertIn('          echo "configurations=[\\"debug\\"]" >> "$GITHUB_OUTPUT"', self.ci)
        self.assertNotIn("run_fuzz", self.ci)

    def test_baseline_keeps_check_names(self):
        self.assertIn("  compute-configurations:\n", self.ci)
        self.assertIn("  test-matrix:\n", self.ci)
        self.assertIn("      configuration: ${{ needs.compute-configurations.outputs.configurations }}\n", self.ci)

    def test_baseline_fuzz_job_moved_out(self):
        self.assertNotIn("  fuzz:\n", self.ci)

    def test_optin_triggers(self):
        # opened admits the labels a PR carries at creation, which fire no labeled event.
        self.assertIn("    types: [opened, synchronize, reopened, labeled]\n", self.optin)

    def test_optin_has_no_workflow_level_concurrency(self):
        # A workflow-level group would make different opt-ins cancel each other.
        self.assertNotIn("\nconcurrency:", self.optin)

    def test_optin_gating_and_concurrency(self):
        for label, optin in self.OPTINS.items():
            with self.subTest(label=label):
                block = self.optin_job("fuzz" if optin == "fuzz" else "test-" + optin)
                self.assertIn(
                    "    if: >-\n"
                    f"      (github.event.action == 'labeled' && github.event.label.name == '{label}') ||\n"
                    f"      (github.event.action != 'labeled' && contains(github.event.pull_request.labels.*.name, '{label}'))\n",
                    block)
                self.assertIn(
                    "    concurrency:\n"
                    f"      group: pr-ci-optin-${{{{ github.event.pull_request.number }}}}-{optin}\n"
                    "      cancel-in-progress: true\n",
                    block)

    def test_optin_test_jobs_call_the_shared_workflow(self):
        for optin in ("release", "asan", "tsan"):
            with self.subTest(optin=optin):
                block = self.optin_job("test-" + optin)
                self.assertIn(f"      configuration: '[\"{optin}\"]'\n", block)
                # Distinct per caller: callers sharing one run must differ, or
                # the shared cache artifact name collides.
                self.assertIn(f"      artifact_suffix: optin-{optin}\n", block)
                self.assertIn("    uses: ./.github/workflows/test_workflow.yml\n", block)

    def test_optin_fuzz_job(self):
        block = self.optin_job("fuzz")
        self.assertIn("        run: ./gradlew :ddprof-lib:fuzz:fuzz -Pfuzz-duration=120 --no-daemon\n", block)
        # A fuzz crash must not block the PR; its crashes surface through the
        # failure-only artifact upload, and the timeout bounds runner spend.
        self.assertIn("    continue-on-error: true\n", block)
        self.assertIn("    timeout-minutes: 30\n", block)
        self.assertIn("      - name: Upload crash artifacts\n"
                      "        if: failure()\n"
                      "        uses: actions/upload-artifact@", block)

    def test_bookkeeping_labels_admit_nothing(self):
        # Only the four opt-in labels may gate a job in either workflow, so
        # dog-sitter or any other bookkeeping label admits nothing.
        text = self.ci + self.optin
        gated = set(re.findall(r"github\.event\.label\.name == '([^']+)'", text))
        gated |= set(re.findall(r"github\.event\.pull_request\.labels\.\*\.name, '([^']+)'", text))
        self.assertEqual(set(self.OPTINS), gated)
        self.assertNotIn("dog-sitter", text)


if __name__ == "__main__":
    unittest.main()
