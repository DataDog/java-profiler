#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Runs the build-test-review skill's Python test files. With CI set, the Bubblewrap and
# Pi extension cases fail instead of skipping when bwrap or Node.js 22.6+ is missing.
# Run with: bash utils/tests/test_build_test_review_skill.sh

set -euo pipefail

SKILL_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.agents/skills/build-test-review" && pwd)
status=0
for test in regression-drive.py test_workflow_checkout.py test_s3_sandbox.py; do
  python3 -B "$SKILL_DIR/$test" || { echo "FAIL: $test" >&2; status=1; }
done
exit $status
