# Copyright 2026, Datadog, Inc.
"""Contracts between certification, its status waiter, and offline CI tests."""

from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[3]


def job(text, name, indent="  "):
    """Read a named job at its caller's indentation without a YAML dependency."""
    prefix = re.escape(indent)
    match = re.search(r"^" + prefix + re.escape(name) + r":\n(.*?)(?=^" + prefix + r"\S|\Z)",
                      text, re.MULTILINE | re.DOTALL)
    if match is None:
        raise AssertionError("Missing job " + name)
    return match.group(1)


class CertificationWorkflowTest(unittest.TestCase):
    def setUp(self):
        self.workflow = (ROOT / ".github/workflows/certification.yml").read_text()
        self.integration = job(self.workflow, "gitlab-integration")

    def test_no_gitlab_credentials_or_direct_api_access(self):
        for removed in ("GITLAB_API_TOKEN", "GITLAB_TOKEN", "PRIVATE-TOKEN",
                        "gitlab.ddbuild.io", "INTEGRATION_JOBS"):
            with self.subTest(removed=removed):
                self.assertNotIn(removed, self.workflow)

    def test_waiter_has_candidate_checkout_and_read_only_permissions(self):
        self.assertIn("if: github.ref == 'refs/heads/main'", self.integration)
        self.assertIn("timeout-minutes: 420", self.integration)
        self.assertRegex(self.integration, r"uses: actions/checkout@[0-9a-f]{40}")
        self.assertIn("ref: ${{ github.sha }}", self.integration)
        self.assertIn("persist-credentials: false", self.integration)
        self.assertRegex(self.integration,
                         r"permissions:\n      contents: read\n      statuses: read\n")
        self.assertIn("GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}", self.integration)
        self.assertIn("run: python3 .github/scripts/wait_for_integration.py",
                      self.integration)
        self.assertNotIn("write", self.integration)

    def test_certification_and_failure_report_still_depend_on_integration(self):
        for name in ("certify", "report-failure"):
            self.assertIn("needs: [test-debug, test-asan, slow-test-debug, "
                          "slow-test-asan, fuzz, gitlab-integration", job(self.workflow, name))
        self.assertIn('--suite "testDebug+testAsan (regular+slow, gtests), fuzz, '
                      'dd-trace-integration"', job(self.workflow, "certify"))
        self.assertIn("for job in test-debug test-asan slow-test-debug slow-test-asan "
                      "fuzz gitlab-integration certify; do",
                      job(self.workflow, "report-failure"))

    def test_gitlab_execution_gate_cannot_be_a_green_branch_noop(self):
        text = (ROOT / ".gitlab/dd-trace-integration/.gitlab-ci.yml").read_text()
        block = job(text, "certify-dd-trace-integration", indent="")
        self.assertIn("before_script: []", block)
        self.assertNotIn("allow_failure: true", block)
        self.assertIn("- bash .gitlab/dd-trace-integration/certify-main.sh", block)
        rules = re.search(r"^  rules:\n(.*?)(?=^  \S|\Z)", block,
                          re.MULTILINE | re.DOTALL)
        self.assertIsNotNone(rules)
        self.assertEqual(rules.group(1).strip(), '''- if: '$JDK_VERSION != null || $DEBUG_LEVEL != null || $HASH != null || $DOWNSTREAM != null'
      when: never
    - if: '$CI_PIPELINE_SOURCE == "push" && $CI_COMMIT_BRANCH == "main"'
      when: always
    - when: never''')
        needs = set(re.findall(r"^    - job: (.+)$", block, re.MULTILINE))
        self.assertEqual(needs, {"prepare:start", "prepare-patched-agent",
                                 "integration-test-x64-glibc", "integration-test-x64-musl",
                                 "integration-test-arm64-glibc", "integration-test-arm64-musl"})
        for name in needs:
            self.assertIn(f"- job: {name}\n      artifacts: true", block)
        self.assertNotIn("optional: true", block)

    def test_existing_pr_integration_jobs_remain_available(self):
        text = (ROOT / ".gitlab/dd-trace-integration/.gitlab-ci.yml").read_text()
        for name in ("prepare-patched-agent", ".integration_test_base", "post-pr-comment"):
            with self.subTest(name=name):
                block = job(text, name, indent="")
                self.assertIn("- when: on_success", block)
                self.assertNotIn('$CI_COMMIT_BRANCH == "main"', block)

    def test_main_gate_script_is_syntax_checked_and_linted_in_ci(self):
        ci = (ROOT / ".github/workflows/ci.yml").read_text()
        block = job(ci, "ci-script-tests")
        self.assertIn("          bash -n .gitlab/dd-trace-integration/certify-main.sh\n", block)
        self.assertEqual(block.count(".gitlab/dd-trace-integration/certify-main.sh"), 2)

    def test_offline_ci_runs_certification_test_family(self):
        ci = (ROOT / ".github/workflows/ci.yml").read_text()
        self.assertIn("python3 -m unittest discover -s .github/scripts/tests "
                      "-p 'test_certification_*.py'", job(ci, "release-automation-tests"))

    def test_certification_publisher_uses_the_dedicated_pool(self):
        """Trust policy, producer and waiter must pin one publisher identity."""
        policy = (ROOT / ".github/chainguard/java-profiler-certify-main.sts.yaml").read_text()
        self.assertIn("issuer: https://gitlab.ddbuild.io", policy)
        self.assertIn(
            'subject_pattern: "project_path:DataDog/java-profiler:ref_type:branch:ref:main"',
            policy)
        self.assertIn("  pipeline_source: push", policy)
        self.assertIn("  environment: certify-main", policy)
        self.assertIn("permissions:\n  statuses: write", policy)
        # ref_protected must not return: the mirror's protection state is not
        # an authorization fact (SECENG ID tokens reference).
        self.assertNotIn("ref_protected", policy)

        producer = (ROOT / ".gitlab/dd-trace-integration/certify-main.sh").read_text()
        self.assertIn('PUBLISHER_POLICY="java-profiler-certify-main"', producer)
        self.assertIn('PUBLISHER_POOL="java-profiler-certify-main"', producer)
        self.assertIn('--pool-name "${PUBLISHER_POOL}"', producer)
        waiter = (ROOT / ".github/scripts/wait_for_integration.py").read_text()

        def value(text, name, quoted=True):
            delim = '\"' if quoted else ''
            match = re.search(r'^' + name + r' = ' + delim + r'([^"\n]+)' + delim + r'$',
                              text, re.MULTILINE) or \
                re.search(r'^' + name + r'="([^"]+)"$', text, re.MULTILINE)
            self.assertIsNotNone(match, name + " is not a single literal string")
            return match.group(1)

        # The producer's status context and the waiter's required context must
        # stay one string: a drift only ends in the waiter's silent timeout.
        self.assertEqual(value(producer, "PUBLISHER_CONTEXT"),
                         re.search(r'REQUIRED_CONTEXTS = \("([^"]+)"', waiter).group(1))

    def test_certify_job_declares_the_publisher_environment_and_token(self):
        text = (ROOT / ".gitlab/dd-trace-integration/.gitlab-ci.yml").read_text()
        block = job(text, "certify-dd-trace-integration", indent="")
        self.assertIn("  environment:\n    name: certify-main", block)
        self.assertIn("  id_tokens:\n    DDOCTOSTS_ID_TOKEN:\n      aud: dd-octo-sts", block)
        # The publisher mint needs the dd-octo-sts CLI; PREPARE_IMAGE is not
        # guaranteed to carry it.
        self.assertIn("image: registry.ddbuild.io/images/dd-octo-sts-ci-base:", block)
        self.assertNotIn("image: ${PREPARE_IMAGE}", block)


if __name__ == "__main__":
    unittest.main()
