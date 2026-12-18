# Copyright 2026, Datadog, Inc.
"""Exercise the main-only producer with real quarantine validation and aggregation."""

import datetime
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[3]
SOURCE_DIR = ROOT / ".gitlab/dd-trace-integration"
PLATFORMS = (
    "glibc-x64-hotspot", "glibc-x64-openj9", "glibc-arm64-hotspot", "glibc-arm64-openj9",
    "musl-x64-hotspot", "musl-x64-openj9", "musl-arm64-hotspot", "musl-arm64-openj9",
)
JDKS = (8, 11, 17, 21, 25)


class MainIntegrationGateTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(prefix="main-integration-gate-")
        self.addCleanup(directory.cleanup)
        self.work = Path(directory.name)
        self.gate = self.work / ".gitlab/dd-trace-integration"
        self.gate.mkdir(parents=True)
        for name in ("certify-main.sh", "validate-quarantine.sh",
                     "post-pr-comment.sh", "quarantine-lib.sh"):
            shutil.copy(SOURCE_DIR / name, self.gate / name)
        # post-pr-comment.sh resolves its comment poster relative to the copied
        # tree, so the poster must be copied at the same relative depth.
        (self.gate.parent / "scripts").mkdir()
        shutil.copy(SOURCE_DIR.parent / "scripts/upsert-github-pr-comment.sh",
                    self.gate.parent / "scripts/upsert-github-pr-comment.sh")
        self.results = self.work / "integration-test-results"
        for platform in PLATFORMS:
            for jdk in JDKS:
                config = f"{platform}-jdk{jdk}"
                cell = self.results / config
                cell.mkdir(parents=True)
                for scenario in ("profiler-only", "tracer-profiler"):
                    (cell / f"{scenario}-{config}.log").write_text("SUCCESS: validated\n")
        self.prepared = self.work / "ddprof-commit-sha.txt"
        self.quarantine = self.gate / "quarantine.txt"
        self.quarantine.write_text("")
        self.body = self.work / "body.md"
        self.network = self.work / "network-attempt"
        self.mint = self.work / "mint-attempt"
        self.posts = self.work / "status-posts"
        binary = self.work / "bin"
        binary.mkdir()
        for command in ("wget", "gh"):
            stub = binary / command
            stub.write_text('#!/bin/sh\nprintf "%s\\n" "$0 $*" >> "$NETWORK_ATTEMPT_MARKER"\nexit 97\n')
            stub.chmod(0o700)
        # The publisher mint and the status post are the only sanctioned network
        # operations; the negative exits let the tests drive their failure paths.
        stub = binary / "dd-octo-sts"
        stub.write_text('#!/bin/sh\nprintf "%s\\n" "$0 $*" >> "$MINT_MARKER"\n'
                        'if [ -n "${MINT_EXIT:-}" ] && [ "$MINT_EXIT" != "0" ]; then\n'
                        '  echo "mint failed" >&2\n  exit "$MINT_EXIT"\nfi\n'
                        'echo "${MINT_TOKEN:-ghs_test_token_value}"\n')
        stub.chmod(0o700)
        stub = binary / "curl"
        stub.write_text('#!/bin/sh\nprintf "%s\\n" "$0 $*" >> "$CURL_MARKER"\n'
                        'if [ -n "${STATUS_EXIT:-}" ] && [ "$STATUS_EXIT" != "0" ]; then\n'
                        '  exit "$STATUS_EXIT"\nfi\n'
                        'prev=\nfor a in "$@"; do\n'
                        '  if [ "$prev" = "-H" ] && [ "${a#@}" != "$a" ]; then\n'
                        '    sed "s/^/HEADER /" "${a#@}" >> "$CURL_MARKER"\n'
                        '  fi\n'
                        '  prev="$a"\ndone\n'
                        'echo "{\"id\":1}"\n')
        stub.chmod(0o700)
        self.env = dict(os.environ, PATH=str(binary) + os.pathsep + os.defpath,
                        CI_PIPELINE_SOURCE="push", CI_COMMIT_BRANCH="main",
                        CANCELLED="", QUARANTINE_LIST=str(self.work / "attacker-quarantine-list"),
                        COMMENT_BODY_FILE=str(self.body), NETWORK_ATTEMPT_MARKER=str(self.network),
                        MINT_MARKER=str(self.mint), CURL_MARKER=str(self.posts),
                        MINT_EXIT="", STATUS_EXIT="",
                        DDPROF_COMMIT_BRANCH="incorrect-inherited-branch", DDPROF_COMMIT_SHA="f" * 40)
        for token in ("GITHUB_TOKEN", "GH_TOKEN", "DDOCTOSTS_ID_TOKEN"):
            self.env.pop(token, None)
        self.git("init", "-q")
        self.commit_policy()

    def git(self, *args):
        env = dict(self.env, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")
        return subprocess.check_output(["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                                        *args], cwd=self.work, env=env, text=True).strip()

    def commit_policy(self):
        self.git("add", "-A", "--", str(self.quarantine))
        self.git("commit", "-qm", "fixture policy")
        self.sha = self.git("rev-parse", "HEAD")
        self.env["CI_COMMIT_SHA"] = self.sha
        self.prepared.write_text(self.sha + "\n")

    def run_gate(self, **changes):
        env = dict(self.env)
        for key, value in changes.items():
            if value is None:
                env.pop(key, None)
            else:
                env[key] = value
        for marker in (self.network, self.mint, self.posts):
            marker.unlink(missing_ok=True)
        result = subprocess.run(["bash", str(self.gate / "certify-main.sh")], cwd=self.work, env=env,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                text=True, timeout=30)
        # Beyond the sanctioned publisher mint and status post, no network
        # binary may ever run; a mint or post failure must fail the job.
        self.assertFalse(self.network.exists(), "Certification ran a non-publisher network binary")
        return result

    def assert_publisher(self, state, *, minted=True, token="ghs_test_token_value",
                         target_url=None):
        """The verdict must be posted under the pinned pool, context and SHA."""
        if not minted:
            self.assertFalse(self.mint.exists())
            self.assertFalse(self.posts.exists())
            return
        self.assertTrue(self.mint.exists(), "Certification did not mint a publisher token")
        mint = self.mint.read_text().strip().splitlines()
        self.assertEqual(len(mint), 1)
        for needle in ("--scope DataDog/java-profiler", "--policy java-profiler-certify-main",
                       "--pool-name java-profiler-certify-main"):
            self.assertIn(needle, mint[0])
        posts = self.posts.read_text().strip().splitlines()
        # The argv line is the only non-HEADER line: exactly one status post.
        self.assertEqual([line for line in posts if not line.startswith("HEADER ")], [posts[0]])
        self.assertIn("-X POST", posts[0])
        self.assertIn("https://api.github.com/repos/DataDog/java-profiler/statuses/" + self.sha,
                      posts[0])
        # The bearer token must reach curl through the header file, never argv;
        # the stub snapshots the header file into the marker (HEADER lines).
        headers = [line.removeprefix("HEADER ") for line in posts[1:] if line.startswith("HEADER ")]
        self.assertEqual(headers, ["Authorization: Bearer " + token])
        self.assertNotIn(token, posts[0])
        payload = json.loads(posts[0].split(" -d ", 1)[1].rsplit(" ", 1)[0])
        self.assertEqual(payload["state"], state)
        self.assertEqual(payload["context"], "certify-main/dd-trace-integration")
        self.assertEqual(payload.get("target_url"), target_url)

    def assert_no_publisher(self):
        self.assertFalse(self.mint.exists())
        self.assertFalse(self.posts.exists())

    def assert_blocked(self, message, **changes):
        result = self.run_gate(**changes)
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn(message, result.stdout)
        return result

    def fail_scenario(self):
        config = "glibc-x64-openj9-jdk25"
        path = self.results / config / f"profiler-only-{config}.log"
        path.write_text("VALIDATION_FAILED\n")
        return config

    def write_quarantine(self, config, *, expired=False):
        today = datetime.datetime.now(datetime.timezone.utc).date()
        added = today - datetime.timedelta(days=7)
        review = today + datetime.timedelta(days=-1 if expired else 7)
        self.quarantine.write_text(
            f"{config}/profiler-only | PROF-16810 | {added} | {review} | confirmed flake\n")
        self.commit_policy()

    def test_main_push_with_real_complete_results_publishes_success(self):
        result = self.run_gate()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assert_publisher("success")
        self.assertIn("All 30 integration tests passed", self.body.read_text())
        self.assertIn("10 not applicable", self.body.read_text())
        self.assertIn("`" + self.sha[:8] + "`", self.body.read_text())
        self.assertNotIn("`" + "f" * 8 + "`", self.body.read_text())
        self.assertIn("Skipping PR comment for branch: main", result.stdout)
        self.assertIn("0 quarantined scenario(s), all valid", result.stdout)

    def test_non_main_branches_cannot_attest_even_with_valid_artifacts(self):
        for branch in ("topic-with-no-pr", "main-other", "release/1.2._", "", None):
            with self.subTest(branch=branch):
                self.assert_blocked("requires a main push pipeline", CI_COMMIT_BRANCH=branch)
        self.assertFalse(self.body.exists())
        self.assert_no_publisher()

    def test_non_push_sources_cannot_attest(self):
        for source in ("schedule", "web", "trigger", "pipeline", "merge_request_event", "", None):
            with self.subTest(source=source):
                self.assert_blocked("requires a main push pipeline", CI_PIPELINE_SOURCE=source)
        self.assertFalse(self.body.exists())
        self.assert_no_publisher()

    def test_cancelled_main_must_fail_instead_of_returning_noop_success(self):
        self.assert_blocked("Cancelled integration", CANCELLED="true")
        self.assertFalse(self.body.exists())
        self.assert_publisher("failure")

    def test_non_cancelled_marker_does_not_skip_execution(self):
        result = self.run_gate(CANCELLED="false")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assert_publisher("success")
        self.assertTrue(self.body.exists())

    def test_candidate_sha_is_required_and_must_be_complete(self):
        for candidate in ("", None, "main", "a" * 39, "a" * 41, "g" * 40):
            with self.subTest(candidate=candidate):
                self.assert_blocked("requires a full candidate SHA", CI_COMMIT_SHA=candidate)
        self.assertFalse(self.body.exists())
        self.assert_no_publisher()

    def test_missing_or_mismatched_preparation_cannot_attest(self):
        self.prepared.unlink()
        self.assert_blocked("Prepared agent evidence is missing")
        for artifact in ("", "b" * 40, self.sha + "\nother-pipeline\n"):
            with self.subTest(artifact=artifact):
                self.prepared.write_text(artifact)
                self.assert_blocked("Prepared agent evidence is missing")
        self.assertFalse(self.body.exists())
        self.assert_publisher("failure")

    def test_incomplete_matrix_blocks_the_producer_and_reports_failure(self):
        config = "musl-arm64-hotspot-jdk25"
        (self.results / config / f"tracer-profiler-{config}.log").unlink()
        result = self.assert_blocked("configuration(s) produced no result")
        self.assertIn(config, result.stdout)
        self.assert_publisher("failure")

    def test_empty_results_cannot_attest(self):
        shutil.rmtree(self.results)
        self.assert_blocked("configuration(s) produced no result")
        self.assert_publisher("failure")

    def test_unquarantined_validation_failure_blocks_the_producer(self):
        config = self.fail_scenario()
        self.assert_blocked("integration test(s) failed")
        self.assertIn(config, self.body.read_text())
        self.assert_publisher("failure")

    def test_valid_quarantined_failure_preserves_existing_policy(self):
        config = self.fail_scenario()
        self.write_quarantine(config)
        result = self.run_gate()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assert_publisher("success")
        self.assertIn("Quarantined failures", self.body.read_text())
        self.assertIn(config, self.body.read_text())

    def test_worktree_cannot_replace_the_committed_policy(self):
        self.quarantine.write_text("malformed working-tree entry\n")
        result = self.run_gate()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("0 quarantined scenario(s), all valid", result.stdout)

    def test_expired_quarantine_is_validated_even_when_all_results_pass(self):
        self.write_quarantine("glibc-x64-openj9-jdk25", expired=True)
        self.assert_blocked("review was due")
        self.assertFalse(self.body.exists())
        self.assert_publisher("failure")

    def test_malformed_quarantine_cannot_be_bypassed_by_passing_results(self):
        self.quarantine.write_text("not a valid quarantine entry\n")
        self.commit_policy()
        self.assert_blocked("problem(s)")
        self.assertFalse(self.body.exists())
        self.assert_publisher("failure")

    def test_whitespace_padded_token_is_trimmed_into_the_header(self):
        result = self.run_gate(MINT_TOKEN="  ghs_test_token_value \n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assert_publisher("success", token="ghs_test_token_value")

    def test_whitespace_only_mint_output_blocks_the_producer(self):
        result = self.run_gate(MINT_TOKEN="   ")
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn("mint returned nothing", result.stdout)
        self.assertFalse(self.posts.exists())

    def test_pipeline_url_is_carried_as_the_status_target(self):
        url = "https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/1234"
        result = self.run_gate(CI_PIPELINE_URL=url)
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assert_publisher("success", target_url=url)

    def test_cancelled_candidate_reports_failure_even_when_the_mint_fails(self):
        result = self.run_gate(CANCELLED="true", MINT_EXIT="1")
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn("Cancelled integration", result.stdout)
        self.assertIn("Could not publish the failure status", result.stdout)
        self.assertFalse(self.posts.exists())

    def test_publisher_mint_failure_blocks_a_green_producer(self):
        result = self.run_gate(MINT_EXIT="1")
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn("Cannot mint the certification publisher token", result.stdout)
        self.assertFalse(self.posts.exists())

    def test_status_post_failure_blocks_a_green_producer(self):
        result = self.run_gate(STATUS_EXIT="1")
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn("Cannot publish the certify-main/dd-trace-integration status", result.stdout)

    def test_missing_quarantine_file_cannot_attest(self):
        self.quarantine.unlink()
        self.commit_policy()
        self.assert_blocked("Cannot read the quarantine list from the candidate commit")
        self.assertFalse(self.body.exists())
        self.assert_publisher("failure")


if __name__ == "__main__":
    unittest.main()
