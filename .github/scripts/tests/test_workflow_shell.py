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

    def run_step(self, script, expressions=None, *, expected_exit=0, expected_error=None, **env):
        expressions = expressions or {}
        script = re.sub(r"\$\{\{\s*(\S+?)\s*\}\}",
                        lambda match: expressions[match[1]], script)
        self.assertNotIn("${{", script, "Unhandled GitHub expression")
        result = subprocess.run(
            ["/bin/bash", "-e"], input=script, cwd=self.sandbox, text=True,
            env={"PATH": f"{self.stub_dir}:/usr/bin:/bin", "HOME": str(self.sandbox), **env},
            capture_output=True, timeout=10,
        )
        self.assertEqual(result.returncode, expected_exit, result.stderr + result.stdout)
        if expected_error is not None:
            self.assertIn(expected_error, result.stderr)
        return result.stdout

    def test_configurations_write_outputs_to_path_with_spaces(self):
        script = step_script("ci.yml", "Compute test configurations")
        output = self.sandbox / "github outputs"
        self.run_step(script, {}, GITHUB_OUTPUT=str(output))
        self.assertEqual(output.read_text(), 'configurations=["debug"]\n')

    def test_pr_conventions_bootstrap_requires_validator_on_main_or_pr_head(self):
        script = step_script("pr-conventions.yml",
                             "Check PR template sections and human-review label agreement")
        validator = Path(".github/scripts/check_pr_conventions.py")
        with self.subTest(validator="neither checkout"):
            self.run_step(script, expected_exit=1, expected_error="on neither main nor the PR head")

        head = self.sandbox / "pr-head" / validator
        head.parent.mkdir(parents=True)
        head.write_text('raise SystemExit("must not execute the PR head validator")\n')
        with self.subTest(validator="PR head only"):
            self.assertIn("skipped (bootstrap)", self.run_step(script))

        main = self.sandbox / validator
        main.parent.mkdir(parents=True)
        main.write_text('print("main validator ran")\nraise SystemExit(7)\n')
        with self.subTest(validator="both checkouts"):
            self.assertEqual("main validator ran\n", self.run_step(script, expected_exit=7))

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

    def test_creation_only_emits_handoff_after_successful_new_draft(self):
        script = step_script("gh_release.yml", "Create GitHub release draft")
        self.stub("bin/sleep", '[[ "$1" == 5 ]]')
        self.stub("bin/gh", '''printf '%s\\n' "$*" >> gh-args
case "$*" in
  "api --paginate"*)
    case "$*" in
      *'select(.tag_name == env.RELEASE_TAG) | if .draft then "DRAFT " + .html_url else "PUBLISHED" end'*) ;;
      *) exit 97 ;;
    esac
    printf 'lookup\\n' >> gh-lookups
    [ "$(wc -l < gh-lookups)" -gt "$LIST_FAILURES" ] || exit 1
    printf '%s\\n' "$LIST_TEXT" ;;
  "release create --verify-tag --title $RELEASE_TAG --generate-notes --draft -- $RELEASE_TAG")
    printf '%s\\n' "$DRAFT_URL"
    exit "$CREATE_EXIT" ;;
  *) exit 97 ;;
esac
''')
        output = self.sandbox / "github outputs"
        gh_args = self.sandbox / "gh-args"
        gh_lookups = self.sandbox / "gh-lookups"
        url = "https://example.test/releases/tag/untagged-abc"
        # (list failures before success, list_text, create_exit, expected exit,
        #  writes handoff, gh calls)
        cases = (
            # existing draft: a rerun re-records the alert without creating anything
            (0, "DRAFT " + url, 0, 0, True, 1),
            # pre-existing duplicates: the alert points at the first draft only
            (0, "DRAFT " + url + "\nDRAFT https://example.test/duplicate", 0, 0, True, 1),
            # published release: deliberate no-op, no handoff
            (0, "PUBLISHED", 0, 0, False, 1),
            # a draft wins over a published row regardless of API row order
            (0, "PUBLISHED\nDRAFT " + url, 0, 0, True, 1),
            # no release in the list: safe to create
            (0, "", 0, 0, True, 2),
            # creation failure: nothing emitted
            (0, "", 17, 17, False, 2),
            # transient lookup failures: never create; the rerun re-looks-up
            (3, "", 0, 1, False, 3),
            (1, "", 0, 0, True, 3),
            (2, "", 0, 0, True, 4),
        )
        for failures, list_text, create_exit, expected_exit, writes_output, calls in cases:
            with self.subTest(failures=failures, create_exit=create_exit):
                output.unlink(missing_ok=True)
                gh_args.unlink(missing_ok=True)
                gh_lookups.unlink(missing_ok=True)
                self.run_step(script, expected_exit=expected_exit, GITHUB_OUTPUT=str(output),
                              GH_REPO="example.test", RELEASE_TAG="v_1.53.0", DRAFT_URL=url,
                              LIST_TEXT=list_text, LIST_FAILURES=str(failures),
                              CREATE_EXIT=str(create_exit))
                self.assertEqual(output.exists(), writes_output)
                if writes_output:
                    self.assertEqual(output.read_text(), f"draft_url={url}\n")
                self.assertEqual(len(gh_args.read_text().splitlines()), calls)

    def test_snapshot_or_invalid_release_tag_is_rejected_before_work(self):
        create = step_script("gh_release.yml", "Create GitHub release draft")
        assets = step_script("update_assets.yml", "Validate asset release tag")
        self.stub("bin/gh", "touch gh-called\nexit 97\n")
        output = self.sandbox / "github outputs"
        for script in (create, assets):
            for tag in ("v_1.53.0-SNAPSHOT", "v_1.53", "1.53.0", "v_1.53.0 candidate"):
                with self.subTest(tag=tag):
                    self.run_step(script, expected_exit=1, GITHUB_OUTPUT=str(output),
                                  GITHUB_ENV=str(output), RELEASE_TAG=tag)
                    self.assertFalse(output.exists())
                    self.assertFalse((self.sandbox / "gh-called").exists())
        self.run_step(assets, GITHUB_ENV=str(output), RELEASE_TAG="v_1.53.0")
        self.assertEqual(output.read_text(), "VERSION=1.53.0\n")

    def test_asset_download_retries_until_jar_is_available(self):
        script = step_script("update_assets.yml", "Download Assets")
        self.stub("bin/wget", '''[[ $# == 4 && "$1" == -q && "$2" == -O && "$3" == ddprof-1.53.0.jar.part ]] || exit 97
printf '%s\\n' "$4" >> downloads
if [[ $(wc -l < downloads) -eq 1 ]]; then
  printf partial > "$3"
  exit 1
fi
printf complete > "$3"
''')
        self.stub("bin/sleep", '[[ ! -e ddprof-1.53.0.jar ]]\nprintf "%s\\n" "$*" >> sleeps\n')
        self.run_step(script, VERSION="1.53.0")
        url = "https://repo1.maven.org/maven2/com/datadoghq/ddprof/1.53.0/ddprof-1.53.0.jar"
        self.assertEqual((self.sandbox / "downloads").read_text().splitlines(), [url, url])
        self.assertEqual((self.sandbox / "sleeps").read_text(), "30\n")
        self.assertEqual((self.sandbox / "ddprof-1.53.0.jar").read_text(), "complete")
        self.assertFalse((self.sandbox / "ddprof-1.53.0.jar.part").exists())

    def test_alert_marker_requires_known_draft(self):
        script = step_script("release-alert.yml", "Find release draft")
        self.stub("bin/timeout", '[[ "$1" == 20 && "$2" == gh ]]\nshift\nexec "$@"\n')
        self.stub("bin/sleep", '[[ "$1" == 5 ]]\n')
        self.stub("bin/gh", '''case "$*" in
  "api --paginate repos/example.test/releases?per_page=100 --jq .[] | [.tag_name, (.draft|tostring), .html_url] | @tsv") ;;
  *) exit 97 ;;
esac
printf 'lookup\\n' >> gh-called
[[ $(wc -l < gh-called) -gt "$FAILURES" ]] || exit 1
printf '%s' "$LOOKUP_ROWS"
''')
        output = self.sandbox / "github outputs"
        called = self.sandbox / "gh-called"
        url = "https://example.test/releases/tag/untagged-abc"
        # (known DRAFT_URL input, lookup rows, failures, lookups, marker, exit)
        cases = ((url, "", 0, 0, True, 0),
                 ("", "v_1.53.0\ttrue\t" + url, 0, 1, True, 0),
                 ("", "v_1.53.0\ttrue\t" + url, 2, 3, True, 0),
                 ("", "", 3, 3, False, 1),
                 # duplicate drafts: the first matching draft wins
                 ("", "v_1.53.0\ttrue\t" + url + "\nv_1.53.0\ttrue\thttps://example.test/duplicate", 0, 1, True, 0),
                 # a published release satisfies the lookup as a silent no-op
                 ("", "v_1.53.0\tfalse\thttps://example.test/published", 0, 1, False, 0),
                 # a missing release is not a verified no-draft: retry, then
                 # report unverified so the asset failure is still announced
                 ("", "", 0, 3, False, 1),
                 ("", "other\ttrue\thttps://example.test/other", 0, 3, False, 1))
        for known, looked_up, failures, lookups, expect_marker, status in cases:
            with self.subTest(known=known, looked_up=looked_up, failures=failures):
                output.unlink(missing_ok=True)
                called.unlink(missing_ok=True)
                stdout = self.run_step(script, expected_exit=status, GITHUB_OUTPUT=str(output),
                                       DRAFT_URL=known, GITHUB_REF_NAME="v_1.53.0",
                                       GH_REPO="example.test",
                                       LOOKUP_ROWS=looked_up, FAILURES=str(failures))
                self.assertEqual(called.read_text().count("lookup\n") if called.exists() else 0, lookups)
                self.assertEqual(output.exists(), expect_marker)
                if expect_marker:
                    self.assertEqual(output.read_text(), f"draft_url={url}\n")
                self.assertEqual("::error::Asset job failed" in stdout, status == 1)

    def test_release_alert_summary_contains_direct_draft_link(self):
        script = step_script("release-alert.yml", "Release alert ready")
        summary = self.sandbox / "step summary"
        url = "https://example.test/releases/tag/untagged-abc"
        self.run_step(script, DRAFT_URL=url, GITHUB_STEP_SUMMARY=str(summary))
        self.assertIn(f"[Open draft]({url})", summary.read_text())

    def test_human_review_labels_workflow_fetches_live_labels_and_events(self):
        script = step_script("pr-human-review-labels.yml", "Validate live human_review:* labels")
        validator_src = Path(__file__).resolve().parents[1] / "check_human_review_labels.py"
        dst = self.sandbox / ".github/scripts/check_human_review_labels.py"
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(validator_src.read_text())
        events_called = self.sandbox / "events-called"
        # Mirror real gh api: reject combining --slurp with --jq.
        self.stub("bin/gh", (
            'has_slurp=0; has_jq=0\n'
            'for a in "$@"; do\n'
            '  [ "$a" = "--slurp" ] && has_slurp=1\n'
            '  [ "$a" = "--jq" ] && has_jq=1\n'
            'done\n'
            'if [ "$has_slurp" -eq 1 ] && [ "$has_jq" -eq 1 ]; then\n'
            '  echo "--slurp is not supported with --jq" >&2; exit 1\n'
            'fi\n'
            'case "$2" in\n'
            '  */labels*) printf "%s\\n" "$LABELS_PAGES" ;;\n'
            '  */events*) echo hit >> "$EVENTS_CALLED"; printf "%s\\n" "$EVENTS_PAGES" ;;\n'
            '  *) echo "unexpected gh api path: $2" >&2; exit 1 ;;\n'
            'esac\n'
        ))
        cases = (
            ("unwaived mandatory skips events", '[[{"name":"human_review:mandatory"}]]', "[]", 0, False),
            ("human waiver passes", '[[{"name":"human_review:recommended"},{"name":"human_review:waived"}]]',
             '[[{"event":"labeled","label":{"name":"human_review:waived"},"actor":{"login":"alice","type":"User"}}]]', 0, True),
            ("bot waiver fails", '[[{"name":"human_review:recommended"},{"name":"human_review:waived"}]]',
             '[[{"event":"labeled","label":{"name":"human_review:waived"},"actor":{"login":"bot[bot]","type":"Bot"}}]]', 1, True),
            ("waiving mandatory fails", '[[{"name":"human_review:mandatory"},{"name":"human_review:waived"}]]',
             '[[{"event":"labeled","label":{"name":"human_review:waived"},"actor":{"login":"alice","type":"User"}}]]', 1, True),
        )
        for name, labels_pages, events_pages, want_rc, want_events in cases:
            with self.subTest(name=name):
                events_called.unlink(missing_ok=True)
                self.run_step(
                    script, expected_exit=want_rc,
                    GITHUB_REPOSITORY="example/repo", PR_NUMBER="42",
                    LABELS_PAGES=labels_pages, EVENTS_PAGES=events_pages,
                    EVENTS_CALLED=str(events_called),
                )
                self.assertEqual(events_called.exists(), want_events)


class WorkflowTriggerSplitTest(unittest.TestCase):
    """Stdlib text assertions pinning the baseline/opt-in CI split: baseline CI
    must never admit label events (any re-admission restarts baseline CI on a
    label addition), each opt-in is admitted only by its own label event or the
    labels a synchronize/reopened PR carries, and concurrency is isolated per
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
        # No opened: creation-time labels fire labeled events of their own.
        self.assertIn("    types: [synchronize, reopened, labeled]\n", self.optin)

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
