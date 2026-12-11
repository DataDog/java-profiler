#!/usr/bin/env bash
# Post aggregated reliability + chaos test results as a single PR comment.
#
# Reads REASON_* variables written to build.env by the reliability/chaos jobs
# (delivered both as dotenv variables and, via chaos:summary, as a merged
# build.env file artifact that is sourced here so the per-job dotenv variable
# limit cannot drop failure reasons).
# and emits a ✅/❌ matrix with failure <details> blocks.
#
# Required env:
#   DDPROF_COMMIT_BRANCH  – branch name used to locate the open PR
# Optional env:
#   CI_PIPELINE_URL

set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# ── Collect failures from REASON_* env vars ────────────────────────────────────

# The chaos:summary rollup artifact: source it so the scans below see reasons
# even when the merged dotenv hit GitLab's per-job variable limit. A missing
# artifact means the chaos reasons are unknown, which must not render as an
# all-green run.
rel_fail=0; rel_failures=""
chaos_fail=0; chaos_failures=""

# The chaos:summary rollup artifact: source it so the scans below see reasons
# even when the merged dotenv hit GitLab's per-job variable limit. A missing
# artifact means the chaos reasons are unknown, which must not render as an
# all-green run.
if [ -f "build.env" ]; then
  while IFS= read -r _reason_line || [ -n "${_reason_line}" ]; do
    case "${_reason_line}" in *=*) export "${_reason_line%%=*}"="${_reason_line#*=}" ;; esac
  done < build.env
else
  chaos_fail=1
  chaos_failures=$'\n⚠️ Chaos results are incomplete: the chaos:summary artifact is missing.'
fi

for key in $(compgen -v | grep -E '^REASON_.*X(jit|memory)$' | sort); do
  reason="${!key}"
  label="${key#REASON_}"
  rel_fail=$((rel_fail + 1))
  detail=$(printf '%s' "${reason//\`/}" | tr ';' '\n')
  rel_failures="${rel_failures}
<details><summary>❌ ${label//_/ }</summary>

\`\`\`
${detail}
\`\`\`

</details>"
done

for key in $(compgen -v | grep -E '^REASON_.*Xchaos$' | sort); do
  reason="${!key}"
  label="${key#REASON_}"
  chaos_fail=$((chaos_fail + 1))
  detail=$(printf '%s' "${reason//\`/}" | tr ';' '\n')
  chaos_failures="${chaos_failures}
<details><summary>❌ chaos: ${label//_/ }</summary>

\`\`\`
${detail}
\`\`\`

</details>"
done

# ── Assemble comment ────────────────────────────────────────────────────────────
total_fail=$((rel_fail + chaos_fail))
if [ "${total_fail}" -gt 0 ]; then
  overall="❌ **${total_fail} failure(s) detected**"
else
  overall="✅ **All reliability & chaos checks passed**"
fi

BODY_FILE=$(mktemp)
trap 'rm -f "${BODY_FILE}"' EXIT
cat > "${BODY_FILE}" <<EOF
## Reliability & Chaos Results

${overall}  Pipeline: ${CI_PIPELINE_URL:-}
${rel_failures}${chaos_failures}
EOF

"${HERE}/../scripts/upsert-github-pr-comment.sh" \
  "reliability-results" "${DDPROF_COMMIT_BRANCH:-}" "${BODY_FILE}"
