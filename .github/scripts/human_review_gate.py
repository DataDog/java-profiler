# Copyright 2026, Datadog, Inc.
"""Mandatory human review gate.

Companion of ``bits_review_gate.py`` and ``codeowner_review_gate.py``:
publishes the ``human-review-gate`` commit status for the same resolved
head SHAs, in the same trusted publish job and with the same status
token. A pull request carrying the ``human_review:mandatory`` label
requires an approving review from a login listed in the checked-in owner
roster (``.github/scripts/owner_roster.txt``), by someone other than the
PR author, bound to the evaluated head commit — the same approval
contract ``codeowner_review_gate`` enforces for sensitive paths, applied
to the whole pull request regardless of the changed paths. A pull
request without the label passes without a review.

The label is the switch because branch rulesets cannot condition on
labels: the ruleset demands this status for every pull request based on
``main``, and the status decides from the label. The decision is
fail-closed: any read error or malformed input publishes ``failure``,
never a pass. The roster is read from the trusted ``refs/heads/main``
checkout the publish job makes — never from a pull request head, which
the author could edit. The gate reads only PR metadata and reviews,
never head content, so a fork head needs no special handling here.
"""

import argparse
import os
import sys

import bits_review_gate as gate
import codeowner_review_gate as cogate

STATUS_CONTEXT = "human-review-gate"
#: The label that switches the review requirement on for one PR.
LABEL = "human_review:mandatory"
#: The bases this gate evaluates. Enforcement matches: the branch ruleset
#: that requires this status targets only main today, so a release-base
#: head gets a status only when the sweep sees it through a main PR
#: sharing the SHA.
_RELEASE_PREFIX = "release/"


class HumanReviewClient(gate.GitHubClient):
    """GitHubClient plus the open-PR listing this gate adds."""

    def list_open_prs(self):
        """Every open PR, all pages, drafts included, any base."""
        url = "%s/repos/%s/pulls?state=open&per_page=%d" % (
            self._api_url, self._repo, gate.REST_PER_PAGE)
        return self._fetch_json_pages(url)


def _labeled(labels):
    """True when the PR record's labels carry the mandatory-review label.

    The comparison is case-insensitive: a differently cased label must
    switch the requirement on, never silently off. A malformed labels
    value is a failed read, never a pass.
    """
    if not isinstance(labels, list):
        raise gate.ApiError("PR record carries no labels list")
    for label in labels:
        if not isinstance(label, dict) or not isinstance(label.get("name"), str):
            raise gate.ApiError("malformed label entry")
        if label["name"].lower() == LABEL:
            return True
    return False


def _gated_base(base_ref):
    """True when the PR's base branch is inside the gate's scope."""
    return base_ref == "main" or base_ref.startswith(_RELEASE_PREFIX)


def _scoped_members(open_prs, sha):
    """The PRs of one open-PR listing that this gate evaluates for ``sha``
    — head ``sha``, base inside the gate's scope — or None when a record
    is malformed.

    A record with a missing or malformed head SHA or base cannot be scoped
    to this SHA: skipping it would leave a labeled PR unchecked, so it
    fails the whole snapshot.
    """
    members = []
    for pr in open_prs:
        if not isinstance(pr, dict):
            return None
        head = pr.get("head")
        if not isinstance(head, dict) or not isinstance(head.get("sha"), str):
            return None
        if head.get("sha") != sha:
            continue
        base = pr.get("base")
        base_ref = base.get("ref") if isinstance(base, dict) else None
        if not isinstance(base_ref, str):
            return None
        if _gated_base(base_ref):
            members.append(pr)
    return members


def evaluate_sha(sha, client):
    """The decision for one head SHA: ``(kind, state, description,
    target_url)``.

    Every open PR based on ``main`` or a release branch whose head is
    ``sha`` must pass. The decision is fail-closed: an unreadable roster
    fails every labeled PR, and a failed read or a malformed record
    publishes ``failure`` — a transient API outage must never yield a
    pass. ``kind`` is ``"empty"`` when no open PR sits at ``sha`` (or one
    moved away mid-read): the caller writes nothing, so a closed or
    advanced head cannot inherit a stale success.
    """
    try:
        open_prs = client.list_open_prs()
    except (gate.ApiError, gate.RateLimitError):
        return ("failure", "failure", "cannot evaluate: pulls read failed", None)
    members = _scoped_members(open_prs, sha)
    if members is None:
        return ("failure", "failure", "cannot evaluate: malformed PR record", None)
    # The roster is immutable for this evaluation (the publish job reads a
    # pinned checkout), so it is loaded once for every PR: a load failure
    # fails each labeled PR and leaves unlabeled decisions untouched.
    roster = None
    try:
        roster = cogate.load_roster(cogate.ROSTER_PATH)
    except gate.ApiError:
        # roster stays None: every labeled PR below fails with
        # "owner roster unreadable" — an unreadable roster can never
        # satisfy the label's approval requirement.
        pass
    decisions = []
    approved_prs = []
    approved_author = {}
    labeled_prs = {}
    for pr in members:
        number = pr.get("number")
        user = pr.get("user")
        if not isinstance(number, int) or not isinstance(user, dict) \
                or not isinstance(user.get("login"), str):
            # Without a usable author identity the self-approval exclusion
            # cannot hold, so the record is malformed, not merely odd.
            return ("failure", "failure", "cannot evaluate: malformed PR record", None)
        try:
            labeled = _labeled(pr.get("labels"))
        except gate.ApiError as error:
            return ("failure", "failure", "cannot evaluate: %s" % (error,), None)
        labeled_prs[number] = labeled
        if not labeled:
            decisions.append((number, "pass", None))
            continue
        if roster is None:
            decisions.append((number, "failure",
                              "cannot evaluate: owner roster unreadable"))
            continue
        try:
            records = cogate._validated_reviews(
                client.fetch_reviews(number), number)
        except gate.RateLimitError:
            decisions.append((number, "failure",
                              "cannot evaluate: PR %d reviews read failed" % (number,)))
            continue
        except gate.ApiError as error:
            decisions.append((number, "failure", "cannot evaluate: %s" % (error,)))
            continue
        if cogate.owner_approval(records, user["login"], roster, sha):
            decisions.append((number, "pass", None))
            approved_prs.append(number)
            approved_author[number] = user["login"]
        else:
            decisions.append((
                number, "failure",
                "%s: approval from %s (listed in .github/scripts/"
                "owner_roster.txt) required" % (LABEL, cogate.OWNER_TEAM),
            ))
    failures = [decision for decision in decisions if decision[1] != "pass"]
    if failures:
        number, _, description = failures[0]
        return ("failure", "failure", description,
                _pull_url(client, number))
    # Revalidate every contributing PR after the reads: a head that moved
    # on or a PR that closed between the listing and here must not leave a
    # success attached to this SHA — the next evaluation of the new head
    # publishes its own status instead.
    if not members:
        return ("empty", None, None, None)
    for pr in members:
        number = pr["number"]
        try:
            fresh = client.get_pr(number)
        except (gate.ApiError, gate.RateLimitError):
            return ("failure", "failure",
                    "cannot evaluate: PR %d revalidation failed" % (number,),
                    _pull_url(client, number))
        # A malformed record is a failed read, not a settled one: treating
        # it as "moved or closed" would skip the write and leave any
        # recorded success standing.
        fresh_head = fresh.get("head") if isinstance(fresh, dict) else None
        if (not isinstance(fresh, dict)
                or fresh.get("state") not in ("open", "closed")
                or not isinstance(fresh_head, dict)
                or not isinstance(fresh_head.get("sha"), str)
                or not gate._SHA_RE.fullmatch(fresh_head["sha"])):
            return ("failure", "failure",
                    "cannot evaluate: PR %d revalidation failed" % (number,),
                    _pull_url(client, number))
        if fresh["state"] != "open" or fresh_head["sha"] != sha:
            return ("empty", None, None, None)
        try:
            fresh_labeled = _labeled(fresh.get("labels"))
        except gate.ApiError as error:
            return ("failure", "failure", "cannot evaluate: %s" % (error,),
                    _pull_url(client, number))
        if fresh_labeled != labeled_prs[number]:
            return ("failure", "failure",
                    "cannot evaluate: PR %d label changed during evaluation"
                    % (number,),
                    _pull_url(client, number))
    # An approval read earlier can be dismissed before the status lands:
    # the revalidation window is exactly when the author or a maintainer
    # would withdraw it. Re-read the reviews of every PR that passed on an
    # approval and require the approval to still hold on the fresh read.
    for number in approved_prs:
        try:
            fresh_records = cogate._validated_reviews(
                client.fetch_reviews(number), number)
        except (gate.ApiError, gate.RateLimitError):
            return ("failure", "failure",
                    "cannot evaluate: PR %d revalidation failed" % (number,),
                    _pull_url(client, number))
        if not cogate.owner_approval(fresh_records, approved_author[number],
                                     roster, sha):
            return ("failure", "failure",
                    "%s: approval from %s (listed in .github/scripts/"
                    "owner_roster.txt) required" % (LABEL, cogate.OWNER_TEAM),
                    _pull_url(client, number))
    # The per-member refreshes above cannot see a PR that joined the scope
    # after the first listing (a labeled release-based PR retargeted to
    # main while sharing this head SHA). Re-list the complete scoped set
    # and require it to equal the evaluated one before any success.
    try:
        relisted = _scoped_members(client.list_open_prs(), sha)
    except (gate.ApiError, gate.RateLimitError):
        return ("failure", "failure",
                "cannot evaluate: pulls revalidation failed", None)
    if relisted is None:
        return ("failure", "failure", "cannot evaluate: malformed PR record", None)
    if sorted(map(str, (pr.get("number") for pr in relisted))) != sorted(
            str(pr["number"]) for pr in members):
        return ("failure", "failure",
                "cannot evaluate: PR set changed during evaluation", None)
    return ("success", "success", "mandatory human review satisfied", None)


def _pull_url(client, number):
    return "https://github.com/%s/pull/%d" % (client.repo, number)


def publish(sha, client, status_token):
    """Evaluate one head SHA and publish its status. Returns the process
    exit code: 0 for success, 1 for failure or a failed write."""
    kind, state, description, target_url = evaluate_sha(sha, client)
    if kind == "empty":
        return 0
    # GitHub caps status descriptions at 140 characters; an oversized one is
    # rejected with 422 and would leave a stale status in place.
    description = description[:140]
    payload = {"state": state, "context": STATUS_CONTEXT,
               "description": description}
    if target_url:
        payload["target_url"] = target_url
    try:
        recorded = client.read_statuses(sha)
    except (gate.ApiError, gate.RateLimitError):
        recorded = None  # a failed read never suppresses a safety update
    if recorded is not None:
        current = cogate._selected_status(recorded, STATUS_CONTEXT)
        if current is not None and cogate._matches_status(current, payload):
            return 0 if state == "success" else 1
    try:
        client.create_status(sha, payload, status_token)
    except (gate.ApiError, gate.RateLimitError):
        return 1
    return 0 if state == "success" else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    publish_parser = sub.add_parser("publish")
    publish_parser.add_argument("--sha", required=True)
    args = parser.parse_args(argv)
    if not gate._SHA_RE.fullmatch(args.sha):
        parser.error("--sha must be a 40-hex commit SHA")
    if not os.environ.get("STATUS_TOKEN"):
        parser.error("STATUS_TOKEN is not set; the status write cannot be "
                     "authorized")
    repo = os.environ.get("GITHUB_REPOSITORY", "DataDog/java-profiler")
    client = HumanReviewClient(repo)
    return publish(args.sha, client, os.environ.get("STATUS_TOKEN"))


if __name__ == "__main__":
    sys.exit(main())
