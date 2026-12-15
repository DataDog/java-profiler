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

    def run_step(self, script, expressions=None, *, expected_exit=0, **env):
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


if __name__ == "__main__":
    unittest.main()
