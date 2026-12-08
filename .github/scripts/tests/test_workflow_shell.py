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
        script = step_script("ci.yml", "Compute test configurations from PR labels")
        self.stub("bin/gh", 'printf "%s\\n" "$LABELS"\nexit "$GH_EXIT"\n')
        output = self.sandbox / "github outputs"
        cases = (
            ("push", "", "0", "false", '["debug"]'),
            ("pull_request", "test:release\ntest:asan\ntest:tsan\ntest:fuzz", "0",
             "true", '["debug","release","asan","tsan"]'),
            ("pull_request", "unrelated", "0", "false", '["debug"]'),
            ("pull_request", "test:release", "1", "false", '["debug"]'),
        )
        for event, labels, status, fuzz, configurations in cases:
            with self.subTest(event=event, labels=labels, gh_status=status):
                output.unlink(missing_ok=True)
                self.run_step(script, {
                    "github.event_name": event,
                    "github.repository": "example/profiler",
                    "github.event.pull_request.number": "42" if event == "pull_request" else "",
                }, GITHUB_OUTPUT=str(output), LABELS=labels, GH_EXIT=status)
                self.assertEqual(output.read_text(),
                                 f"run_fuzz={fuzz}\nconfigurations={configurations}\n")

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


if __name__ == "__main__":
    unittest.main()
