#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc
#
# Append a release's merged coverage report to its GitHub release notes.
#
# Usage: ./utils/post-coverage-release-notes.sh --tag=v_X.Y.Z --commit=SHA --merged-dir=DIR
#                                               [--run-url=URL] [--timeout=SECONDS] [--poll=SECONDS]
#        ./utils/post-coverage-release-notes.sh --tag=v_X.Y.Z --remove [--timeout=SECONDS] [--poll=SECONDS]
#   --tag=v_X.Y.Z      the release tag whose notes are edited
#   --commit=SHA       the full SHA the tag points to; the report is refused unless it was
#                      measured on that commit, and unless the tag still points to it
#   --merged-dir=DIR   a directory written by utils/merge-coverage.sh (needs summary.md)
#   --remove           only cut the coverage section out of the notes, e.g. when a retag moved
#                      the release to another commit
#   --run-url=URL      workflow run that produced the report; linked from the notes
#   --timeout=SECONDS  how long to wait for the GitHub release to exist (default 3600): the tag
#                      push creates the draft release shortly after the release job
#   --poll=SECONDS     interval of that wait (default 30)
#
# The report is a "Test coverage" section between two HTML-comment markers, so running the script
# again for the same tag replaces the section instead of adding a second one. The rest of the
# notes are kept. Needs gh authenticated with write access to the release.

set -euo pipefail

START_MARKER="<!-- coverage-report:start -->"
END_MARKER="<!-- coverage-report:end -->"
TAG="" COMMIT="" MERGED_DIR="" RUN_URL="" TIMEOUT=3600 POLL=30 REMOVE=false

die() {
    echo "Error: $*" >&2
    exit 1
}

usage() {
    awk 'NR >= 4 { if ($0 !~ /^#/) exit; sub(/^# ?/, ""); print }' "$0"
    exit "${1:-0}"
}

for arg in "$@"; do
    case "$arg" in
        --tag=*) TAG="${arg#*=}" ;;
        --commit=*) COMMIT="${arg#*=}" ;;
        --merged-dir=*) MERGED_DIR="${arg#*=}" ;;
        --remove) REMOVE=true ;;
        --run-url=*) RUN_URL="${arg#*=}" ;;
        --timeout=*) TIMEOUT="${arg#*=}" ;;
        --poll=*) POLL="${arg#*=}" ;;
        --help|-h) usage 0 ;;
        *) echo "Unknown option: $arg" >&2; usage 1 ;;
    esac
done

[[ "$TAG" =~ ^v_[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "--tag must look like v_1.2.3"
[[ "$TIMEOUT" =~ ^[0-9]+$ && "$POLL" =~ ^[1-9][0-9]*$ ]] || die "--timeout and --poll must be numbers (--poll at least 1)"
[[ -z "$RUN_URL" || "$RUN_URL" =~ ^https://[^[:space:]]+$ ]] || die "--run-url must be an https URL"
if ! $REMOVE; then
    [[ "$COMMIT" =~ ^[0-9a-f]{40}$ ]] || die "--commit must be the full 40-character SHA of the tag"
    [[ -n "$MERGED_DIR" && -f "$MERGED_DIR/summary.md" ]] || die "--merged-dir must hold the summary.md of a merged coverage report"
    # The summary names the commit the cells were built from; a report of another commit would be
    # published under this release.
    report_commit=$(sed -n 's/^- Commit: `\([0-9a-f]*\)`.*/\1/p' "$MERGED_DIR/summary.md" | head -n 1)
    [[ "$report_commit" == "$COMMIT" ]] || die "the report was measured on ${report_commit:-an unknown commit}, not on $COMMIT"
fi

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

waited=0
until gh release view "$TAG" >/dev/null 2>&1; do
    (( waited < TIMEOUT )) || die "release $TAG did not exist after ${TIMEOUT}s"
    sleep "$POLL"
    waited=$((waited + POLL))
done

# The tag may have moved since the run that built the report (a retag): publish only for the commit
# the tag points to now. The commits API resolves a tag name through annotated tags to the commit.
if ! $REMOVE; then
    tag_commit=$(gh api "repos/{owner}/{repo}/commits/$TAG" --jq .sha) || die "could not resolve $TAG to a commit"
    [[ "$tag_commit" == "$COMMIT" ]] || die "$TAG points to $tag_commit now, not to $COMMIT; the report does not belong to it"
fi

# The summary's own title is dropped; its sections become subsections of the notes.
if ! $REMOVE; then
    {
        echo "$START_MARKER"
        echo "## Test coverage"
        echo
        if [[ -n "$RUN_URL" ]]; then
            echo "Merged coverage of this release's commit ([workflow run]($RUN_URL))."
            echo
        fi
        sed -e '/^# /d' -e 's/^## /### /' "$MERGED_DIR/summary.md"
        echo "$END_MARKER"
    } > "$WORK/section.md"
else
    : > "$WORK/section.md"
fi

# An earlier section (a re-run) is cut out first, so the notes carry exactly one.
# An opening marker without a closing one (edited by hand) would cut everything after it: refuse.
gh release view "$TAG" --json body --jq .body > "$WORK/current.md"
awk -v s="$START_MARKER" -v e="$END_MARKER" '$0 == s { if (skip) exit 3; skip = 1 } !skip { print } $0 == e { skip = 0 } END { if (skip) exit 3 }' \
    "$WORK/current.md" > "$WORK/body.md" \
    || die "the notes of $TAG have a coverage start marker without a matching end marker; fix them by hand"
# Command substitution drops trailing newlines, so repeated runs do not grow the gap.
body=$(cat "$WORK/body.md")
{
    if $REMOVE; then
        printf '%s\n' "$body"
    else
        [[ -z "$body" ]] || printf '%s\n\n' "$body"
        cat "$WORK/section.md"
    fi
} > "$WORK/notes.md"

gh release edit "$TAG" --notes-file "$WORK/notes.md" >/dev/null
if $REMOVE; then
    echo "Coverage section removed from the notes of $TAG"
else
    echo "Coverage report added to the notes of $TAG"
fi
