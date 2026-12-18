#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.

set -euo pipefail

# The publisher identity of the certification gate: only the job of a main-push
# pipeline that declares the certify-main environment can mint this pool's
# token, and the waiter accepts only this app's status under this context.
GITHUB_REPO="DataDog/java-profiler"
PUBLISHER_POLICY="java-profiler-certify-main"
PUBLISHER_POOL="java-profiler-certify-main"
PUBLISHER_CONTEXT="certify-main/dd-trace-integration"

# Guards that run before a valid candidate SHA exists cannot post a status,
# and the pool policy only mints for main-push pipelines anyway: they exit.
if [ "${CI_PIPELINE_SOURCE:-}" != "push" ] || [ "${CI_COMMIT_BRANCH:-}" != "main" ]; then
  echo "::error::Integration certification requires a main push pipeline" >&2
  exit 1
fi
if ! [[ "${CI_COMMIT_SHA:-}" =~ ^[0-9a-f]{40}$ ]]; then
  echo "::error::Integration certification requires a full candidate SHA" >&2
  exit 1
fi

# One temp tree for the whole run; the EXIT trap cleans it (including the
# publisher's token header file) on every path a signal handler can reach.
policy_dir=$(mktemp -d)
trap 'rm -rf "$policy_dir"' EXIT

# Post the candidate's certification status under the dedicated pool. The
# token goes to curl through a header file, not the command line: argv is
# readable from the process list by anything sharing the runner.
publish_status() {
  local state="$1" token header_file target payload status_url
  token=$(dd-octo-sts token --scope "${GITHUB_REPO}" \
    --policy "${PUBLISHER_POLICY}" --pool-name "${PUBLISHER_POOL}") || {
    echo "::error::Cannot mint the certification publisher token" >&2
    return 1
  }
  token="${token//[$'\t\r\n ']/}"
  if [ -z "${token}" ]; then
    echo "::error::The certification publisher token mint returned nothing" >&2
    return 1
  fi
  header_file="${policy_dir}/auth-header"
  printf 'Authorization: Bearer %s\n' "${token}" > "${header_file}"
  # No jq dependency: the only variable value is the pipeline URL, and it only
  # needs the JSON string escapes for backslash and quote.
  target="${CI_PIPELINE_URL:-}"
  target="${target//\\/\\\\}"
  target="${target//\"/\\\"}"
  if [ -n "${target}" ]; then
    payload=$(printf '{"state":"%s","context":"%s","description":"Quarantine-aware dd-trace-integration certification","target_url":"%s"}' \
      "${state}" "${PUBLISHER_CONTEXT}" "${target}")
  else
    payload=$(printf '{"state":"%s","context":"%s","description":"Quarantine-aware dd-trace-integration certification"}' \
      "${state}" "${PUBLISHER_CONTEXT}")
  fi
  status_url="https://api.github.com/repos/${GITHUB_REPO}/statuses/${CI_COMMIT_SHA}"
  if ! curl -sS -f --max-time 30 -X POST \
      -H "@${header_file}" \
      -H "Accept: application/vnd.github+json" \
      -H "X-GitHub-Api-Version: 2022-11-28" \
      -H "User-Agent: java-profiler-certification" \
      -d "${payload}" "${status_url}" > /dev/null; then
    echo "::error::Cannot publish the ${PUBLISHER_CONTEXT} status" >&2
    return 1
  fi
}

# Every failure past the SHA guard posts a failure status for the candidate:
# the waiter fails fast on an explicit verdict, while a status it never sees
# only ends in its six-hour timeout. Cancellation and missing artifacts must
# fail, never produce a green no-op.
fail() {
  echo "::error::$1" >&2
  publish_status failure || echo "::error::Could not publish the failure status" >&2
  exit 1
}

if [ "${CANCELLED:-}" = "true" ]; then
  fail "Cancelled integration cannot certify a candidate"
fi
if [ ! -f ddprof-commit-sha.txt ] || [ "$(<ddprof-commit-sha.txt)" != "${CI_COMMIT_SHA}" ]; then
  fail "Prepared agent evidence is missing or belongs to another SHA"
fi

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# Both gate scripts accept a list path. Ignore inherited paths and working-tree
# contents: validate and aggregate with the same bytes from the candidate commit.
unset QUARANTINE_LIST
export QUARANTINE_LIST="$policy_dir/quarantine.txt"
if ! git --no-replace-objects -C "$HERE" cat-file blob "$CI_COMMIT_SHA:.gitlab/dd-trace-integration/quarantine.txt" > "$QUARANTINE_LIST"; then
  fail 'Cannot read the quarantine list from the candidate commit'
fi
if ! bash "${HERE}/validate-quarantine.sh"; then
  fail "Quarantine policy validation failed"
fi
# The existing aggregator skips PR posting for main, before obtaining any token.
# Pin its legacy metadata to this pipeline rather than an inherited environment.
export DDPROF_COMMIT_BRANCH=main
export DDPROF_COMMIT_SHA="${CI_COMMIT_SHA}"

# The aggregator's exit code is the verdict; the required GitHub status must
# carry it in both directions. A mint or post failure fails the job: a status
# the waiter never sees ends only in the waiter's timeout, so a silent no-op
# would still certify nothing but would hide the breakage.
if bash "${HERE}/post-pr-comment.sh" integration-test-results; then
  state="success"
else
  state="failure"
fi
if ! publish_status "${state}"; then
  exit 1
fi

if [ "${state}" != "success" ]; then
  exit 1
fi
