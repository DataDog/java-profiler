# Copyright 2026, Datadog, Inc.
"""Pure policy core of the babysit-pr CLI (utils/babysit-pr.py): no I/O.

CI rollup dedupe, the comment trust gate, the thread census, the per-poll decision
(which mechanical actions run in Python and which events wake the LLM worker) and the
status-comment rendering. The CLI fetches every input, calls these functions, and
performs the returned actions.
"""

import ast
import hashlib
import json
import re

SIGNATURE = "<!-- babysit-pr v1 -->"
BITS_CONTEXT = "bits-review/head"
BITS_TRIGGER = "@datadog review"
# The Bits gate publishes its status only for PRs whose base is main (its publisher
# enumerates pulls?state=open&base=main); other bases must not wait for it.
BITS_BASE = "main"
# Bot accounts trusted besides the Bits gate's id allowlist, pinned by account id: a
# login alone would keep trusting the name after the App is deleted and its slug
# re-registered. dd-octo-sts posts CI summaries and the scan-build report through its
# token; chatgpt-codex-connector posts the Codex review comments. "scan-build" is a
# codecheck.yml job name, not an account, so it must not pin anything.
PINNED_BOT_IDS = {"dd-octo-sts": 200755185, "chatgpt-codex-connector": 199175422}
TRUSTED_PERMISSIONS = frozenset({"admin", "maintain", "write"})
GHA_RUN = re.compile(r"/actions/runs/(\d+)(?:/|$)")
# The one CI app whose failing runs the CLI may rerun with the operator's credentials:
# a check's details_url is producer-claimed text, so the run id is only trusted when
# the producing Checks app is GitHub Actions itself.
GHA_APP_SLUG = "github-actions"

# CI Opt-In callers (ci-opt-in.yml) admit their coverage only while the PR carries the
# admitting label. A rerun re-evaluates the original label event, so a rerun of a run
# whose label is gone would re-execute withdrawn coverage and can cancel a newer run.
OPTIN_LABELS = {"test-release": "test:release", "test-asan": "test:asan",
                "test-tsan": "test:tsan", "fuzz": "test:fuzz"}
# A test cell's callee suffix in a check name: test-linux-glibc-amd64 (17, release,
# regular) — the middle field names the configuration, so the same callee string is
# the same cell across callers.
CELL_SUFFIX = re.compile(r" \((\d+), ([^,()]+), (regular|slow)\)$")

POLL_S = 600
IDLE_POLL_S = 1200
# Polls without any new fact before the interval backs off to IDLE_POLL_S.
IDLE_AFTER = 3
# Run-log entries rendered into the status comment; bounds the body below GitHub's
# 65536-character comment limit however long the run log grows.
LOG_ENTRIES = 50
# Hard bound on the rendered status comment (footer and signature included); the
# complete run log and notes stay in local state.
MAX_COMMENT_CHARS = 64000
# One rendered run-log line's fact length; longer facts are kept complete in state.
MAX_FACT_CHARS = 500


def parse_trusted_bot_ids(source):
    """The TRUSTED_BOT_IDS set from bits_review_gate_policy.py, parsed as a Python AST,
    or an empty set (trusts no bot by id) when the literal is missing or has any other
    shape. Integer literals only: digits scraped from source text would keep a
    commented-out or merely mentioned id trusted after it was revoked."""
    try:
        tree = ast.parse(source or "")
    except (SyntaxError, ValueError):
        return frozenset()
    for node in ast.walk(tree):
        if isinstance(node, ast.Assign) and any(
                isinstance(t, ast.Name) and t.id == "TRUSTED_BOT_IDS" for t in node.targets):
            call = node.value
            if not (isinstance(call, ast.Call) and isinstance(call.func, ast.Name)
                    and call.func.id == "frozenset" and len(call.args) == 1):
                return frozenset()
            arg = call.args[0]
            if not (isinstance(arg, (ast.Set, ast.Tuple, ast.List)) and all(
                    isinstance(e, ast.Constant) and type(e.value) is int for e in arg.elts)):
                return frozenset()
            return frozenset(e.value for e in arg.elts)
    return frozenset()


def _gha_producer(run):
    """True when a check run was published by the GitHub Actions app: the one producer
    whose runs rerun-failed-jobs can re-execute, and the only one that may stand in
    for (or mask) another Actions check."""
    return (run.get("app") or {}).get("slug") == GHA_APP_SLUG


def _check_key(run):
    """Attempts of one logical check share the producing Checks app, display name and
    workflow: the display name alone is not producer identity (two workflows can publish
    the same check name, and one workflow's newer result must not erase the other's
    failure). The check suite id is deliberately not part of the key for resolved runs:
    a re-triggered workflow publishes a new suite, and a newer run there must supersede
    an older failed one of the same workflow. Runs whose workflow could not be resolved
    fall back to their own suite, so unresolved attempts stay distinct instead of one
    newer success erasing an older unrelated failure."""
    workflow = run.get("workflow_id")
    suite = (run.get("check_suite") or {}).get("id")
    identity = ("workflow", str(workflow)) if workflow else ("suite", str(suite or run.get("id") or ""))
    return ((run.get("app") or {}).get("id"), run.get("name"), identity)


def _run_rank(run):
    """Higher rank wins in dedupe_checks. In-flight over completed: a pending rerun
    must never let a stale result drive a verdict. Among completed runs, a `skipped`
    result never replaces a non-skipped one: an unrelated-label event republishes an
    opt-in check as skipped and would otherwise mask the older failure — a skipped
    result stands only when it is the sole completed result for the name. Newer
    started_at wins within a class; ties keep the earlier entry."""
    completed = run.get("status") == "completed"
    return (not completed,
            0 if (completed and run.get("conclusion") == "skipped") else 1,
            run.get("started_at") or "")


def dedupe_checks(check_runs):
    """{key: run} keeping, per logical check, the highest-ranked attempt by _run_rank."""
    best = {}
    for run in check_runs:
        key = _check_key(run)
        cur = best.get(key)
        if cur is None or _run_rank(run) > _run_rank(cur):
            best[key] = run
    return best


def optin_label(name):
    """The CI Opt-In label a check name belongs to, or None: reusable-workflow calls
    name their checks `<caller> / <callee>`, a plain job names itself (fuzz)."""
    return OPTIN_LABELS.get(name.split(" / ", 1)[0])


def _cell_of(name):
    """The callee string of a `test-matrix / <callee>` check (the baseline matrix),
    when the callee carries a cell suffix; None otherwise. Setup checks (cache-jdks,
    filter-musl-configs) carry no suffix and never transfer."""
    callee = name.split(" / ", 1)[1] if name.startswith("test-matrix / ") else None
    return callee if callee and CELL_SUFFIX.search(callee) else None


def _covered_by_optin(name, run, deduped):
    """True when a failing legacy `test-matrix / <callee>` check is covered by an
    opt-in caller's check of the same cell that is pending, or newer, completed and
    not skipped: the opt-in's pending state or result stands, and retrying the legacy
    run would repeat coverage already in flight."""
    cell = _cell_of(name)
    if cell is None:
        return False
    if not _gha_producer(run):
        return False
    config = CELL_SUFFIX.search(cell).group(2)
    newer = run.get("started_at") or ""
    for key, other in deduped.items():
        if key[1] != "test-%s / %s" % (config, cell):
            continue
        # Producer identity: a same-named success from an unrelated checks app must
        # not count as the legacy cell's replacement — only the Actions app that the
        # opt-in workflow publishes through can supersede a legacy matrix cell.
        if not _gha_producer(other) or key[0] != (run.get("app") or {}).get("id"):
            continue
        if other.get("status") != "completed":
            return True
        if other.get("conclusion") != "skipped" \
                and (other.get("started_at") or "") >= newer:
            return True
    return False


def ci_summary(check_runs, statuses, labels=None):
    """{"state": green|red|pending, "failing", "pending", "cancelled", "stale_optin",
    "running_runs"} over deduped check runs and commit-status contexts, excluding the
    Bits context (reported separately). labels is the PR's current label names, or None
    when unreadable. A failing CI Opt-In check whose admitting label the PR no longer
    carries is stale by intent — the coverage was withdrawn — so it stops counting as
    red and is never retried; an unreadable label list leaves the staleness unknown:
    the check counts as red for reporting, but its rerun is refused (failing entry's
    `stale` is None). A failing legacy test-matrix check covered by a same-cell opt-in
    run is not red either; it is reporting-only — the rerun gate reads the run's job
    list (rerun_authorized), not this rollup. A failing entry carries name, kind
    (gha|gitlab|other), run_id (gha only, and only from the GitHub Actions app) and url;
    running_runs holds the GHA run ids with a check still in flight. No observed non-Bits check and no
    non-Bits status is pending, not green: an unregistered provider must not read as
    all-passing."""
    failing, pending, cancelled, running_runs = [], [], [], set()
    stale_optin = []
    observed = 0
    deduped = dedupe_checks(check_runs)
    # Key tuples can mix None with ints (a run without an app); sort on their string
    # form, the order is only for deterministic output.
    for key, run in sorted(deduped.items(),
                           key=lambda kv: tuple(str(part) for part in kv[0])):
        if key[1] is not None:
            observed += 1
        gha = _gha_producer(run)
        url = run.get("details_url") or ""
        m = GHA_RUN.search(url) if gha and "github.com" in url else None
        # The event key carries this identity: two producers can publish the same
        # display name, and one inbox entry must not swallow the other's failure.
        ident = "%s/%s/%s:%s" % (key[0], key[1], key[2][0], key[2][1])
        if run.get("status") != "completed":
            pending.append(run.get("name"))
            if m:
                running_runs.add(int(m.group(1)))
        elif run.get("conclusion") == "cancelled":
            # Not a failure: the CI workflow's concurrency group cancels superseded runs,
            # and rerunning one of those cancels the live run.
            pending.append(run.get("name"))
            cancelled.append(run.get("name"))
        elif run.get("conclusion") not in ("success", "neutral", "skipped"):
            if _covered_by_optin(run.get("name") or "", run, deduped):
                continue
            lbl = optin_label(run.get("name") or "")
            if lbl is not None:
                if labels is None:
                    # Staleness unknown: red for reporting, but the rerun gate refuses.
                    failing.append({"name": run.get("name"), "kind": "gha" if gha else "other",
                                    "ident": ident, "run_id": int(m.group(1)) if m else None,
                                    "url": url, "stale": None})
                    continue
                if lbl not in labels:
                    # Withdrawn by intent: the red check stays visible on GitHub for
                    # humans, but it neither blocks green nor is ever retried (the
                    # rerun gate reads the run's job list, not this rollup).
                    stale_optin.append(run.get("name"))
                    continue
            failing.append({"name": run.get("name"), "kind": "gha" if gha else "other",
                            "ident": ident, "run_id": int(m.group(1)) if m else None,
                            "url": url, "stale": False})
    latest = {}
    for st in sorted(statuses, key=lambda x: x.get("updated_at") or "", reverse=True):
        latest.setdefault(st.get("context"), st)  # newest update per context; stable on ties
    for ctx, st in sorted(latest.items()):
        if ctx == BITS_CONTEXT:
            continue
        observed += 1
        if st.get("state") == "pending":
            pending.append(ctx)
        elif st.get("state") != "success":
            # A status context is already producer-namespaced; the context is the identity.
            failing.append({"name": ctx, "kind": "gitlab" if ctx.startswith("dd-gitlab/") else "other",
                            "ident": ctx, "run_id": None, "url": st.get("target_url") or ""})
    if not observed:
        pending.append("ci-not-yet-reported")
    state = "red" if failing else "pending" if pending else "green"
    return {"state": state, "failing": failing, "pending": pending, "cancelled": cancelled,
            "stale_optin": stale_optin, "running_runs": running_runs}


def rerun_safe(run, in_flight, pr_number, head):
    """True when `rerun-failed-jobs` on `run` cannot cancel a live run and stays inside
    the run's own coverage. The run must be completed, not cancelled (its concurrency
    group superseded it), of exactly the watched head, and its `pull_requests` must
    name this PR — the check list is commit-scoped, so a run of another PR can surface
    on the same head SHA; an empty, ambiguous or unreadable list leaves ownership
    unknown and refuses too. A newer not-yet-completed run of the same workflow on
    this head holds the concurrency groups the rerun would re-enter, and rerunning
    would cancel it; an unresolvable workflow on either side refuses the same way.
    `in_flight` is the queued and in_progress runs of the watched head."""
    if not run or run.get("status") != "completed" or run.get("conclusion") == "cancelled":
        return False
    if run.get("head_sha") != head:
        return False
    prs = run.get("pull_requests")
    # Exactly one association naming this PR: a run associated with several PRs has an
    # ambiguous original event, and this PR's labels cannot authorize its opt-in
    # coverage — an empty, multi-entry or unreadable list refuses.
    if not isinstance(prs, list) or len(prs) != 1 \
            or not isinstance(prs[0], dict) or prs[0].get("number") != pr_number:
        return False
    started = run.get("run_started_at") or run.get("created_at") or ""
    wf = run.get("workflow_id")
    for r in in_flight or []:
        if not isinstance(r, dict):
            continue
        if r.get("workflow_id") == wf \
                and (r.get("run_started_at") or r.get("created_at") or "") > started:
            return False
    return True


def rerun_authorized(rerunnable_jobs, labels):
    """True when rerun-failed-jobs would execute only coverage the PR still asks for.
    Each rerunnable job re-gates its `if` on the ORIGINAL event's label snapshot
    (ci-opt-in gates on github.event.pull_request.labels), so a job whose admitting
    CI Opt-In label the PR no longer carries would restore withdrawn coverage — its
    name refuses the rerun. An unreadable label list refuses. Baseline jobs (no
    opt-in label) are always covered. The job set is the run's complete rerunnable
    set (any conclusion but success/skipped — the caller widens past `failure` because
    a timed-out or cancelled job re-executes too), read from every page of
    /actions/runs/<id>/jobs; a missing or malformed one refuses at the caller."""
    for name in rerunnable_jobs:
        lbl = optin_label(name or "")
        if lbl is not None and (labels is None or lbl not in labels):
            return False
    return True


def bits_state(statuses):
    """success|failure|pending|missing for the newest bits-review/head status."""
    for st in sorted(statuses, key=lambda x: x.get("updated_at") or "", reverse=True):
        if st.get("context") == BITS_CONTEXT:
            s = st.get("state")
            return "failure" if s in ("failure", "error") else s
    return "missing"


def trust_of(user, pr_author_id, self_id, permission, trusted_ids):
    """True when the account may steer the babysitter: the operator's own PR-author
    account (bound by immutable account id, not login — the author of a third-party PR
    is an ordinary commenter whose trust comes only from permissions), a collaborator
    with admin/maintain/write, or a Bot by allowlisted id or pinned login."""
    if not isinstance(user, dict):
        return False
    uid = user.get("id")
    if user.get("type") == "Bot":
        # A Bot payload without an id must fail closed: get() returns None and
        # None == None would trust every id-less bot.
        return uid is not None and (uid in trusted_ids
                                    or PINNED_BOT_IDS.get(re.sub(r"\[bot\]$", "", user.get("login") or "")) == uid)
    if pr_author_id is not None and uid == pr_author_id and uid == self_id:
        return True
    return permission in TRUSTED_PERMISSIONS


def replied_keys(state):
    """Ids the babysitter already answered, namespaced by comment type: GitHub uses
    separate id spaces for reviews, issue comments and inline comments, and a bare
    integer would hide an unanswered item whose id collides across types."""
    out = set()
    for e in state.get("replied") or []:
        # Bare ints from this PR's own earlier driver iterations are NOT expanded:
        # expanding marks a same-id review answered because an issue comment carried
        # the number. A resurfaced event self-corrects — already_replied recognizes
        # the posted legacy tag and records it instead of posting a duplicate.
        if isinstance(e, str):
            out.add(e)
    return out


def is_own(comment, self_id):
    """A comment posted by the babysitter: the signature AND the babysitter's account id
    (the author shares the account, so the id alone cannot tell them apart)."""
    return (comment.get("user") or {}).get("id") == self_id and \
        (comment.get("body") or "").rstrip().endswith(SIGNATURE)


def census(inline_comments, replied, self_id, pending_review_ids=frozenset()):
    """{root_id: {"root": comment, "answered": bool}} for every inline thread. A thread is
    answered when its root id is in replied (namespaced "inline:<id>" keys) or a reply
    in it is the babysitter's own. Draft (pending-review) threads are excluded: acting
    on an unsubmitted review would expose or act on feedback the human has not
    published."""
    threads = {}
    for c in inline_comments:
        if c.get("pull_request_review_id") in pending_review_ids:
            continue
        if not c.get("in_reply_to_id"):
            threads[c["id"]] = {"root": c, "answered": "inline:%d" % c["id"] in replied}
    for c in inline_comments:
        root = c.get("in_reply_to_id")
        if root in threads and is_own(c, self_id):
            threads[root]["answered"] = True
    return threads


def _event(kind, key, **facts):
    return dict(kind=kind, key=key, **facts)


def _digest(text):
    return hashlib.sha1((text or "").encode("utf-8", "replace")).hexdigest()


def review_event(kind, source, item, **facts):
    """Bind acknowledgments to the content and actor observed for a namespaced source."""
    payload = dict(body=item.get("body") or "", **_brief(item), **facts)
    version = hashlib.sha256(json.dumps([payload, (item.get("user") or {}).get("id")],
                                        sort_keys=True).encode()).hexdigest()
    return _event(kind, source + ":" + version, source=source, **payload)


def review_work(state, snap, trusted):
    """Project deliverable review events, and record the current version of every
    trusted source whether or not it is still deliverable, so acknowledgments can be
    checked against edits, deletions and revocations."""
    self_id = state.get("self_id")
    replied = replied_keys(state)
    surfaced = set(state["surfaced"])
    acked = set(state.get("acked") or {})
    handled = {key.rsplit(":", 1)[0] for key in surfaced if key.startswith("comment:")}
    pending = {r["id"] for r in snap["reviews"] if r.get("state") == "PENDING"}
    threads = census(snap["inline_comments"], replied, self_id, pending)
    events, versions, untrusted, baselines = {}, {}, [], {}
    open_threads = 0

    def version(event, item):
        # An untrusted source contributes no version: its stale body is history,
        # never work the worker may answer.
        if not trusted(item.get("user")):
            untrusted.append(_brief(item))
            return None
        versions[event["source"]] = event["key"]
        return event["key"]

    def deliver(event, item):
        if version(event, item) is not None and event["key"] not in surfaced:
            events[event["source"]] = event

    for tid, thread in sorted(threads.items()):
        root = thread["root"]
        if is_own(root, self_id):
            continue
        ev = review_event("thread", "thread:%d" % tid, root)
        if thread["answered"]:
            version(ev, root)  # answered: version evidence only, never re-delivered
        else:
            deliver(ev, root)
            if ev["source"] in versions and ev["key"] not in acked:
                # Delivered or not, an unanswered trusted thread blocks green_done;
                # an acked thread is the session's split-candidate decision and does
                # not, its record rides the stop summary.
                open_threads += 1
    for r in snap["reviews"]:
        key = "review:%d" % r["id"]
        if r.get("state") == "PENDING" or is_own(r, self_id) \
                or not (r.get("body") or r.get("state") == "CHANGES_REQUESTED"):
            continue
        ev = review_event("review", key, r, state=r.get("state"))
        if key in replied:
            version(ev, r)  # already answered: version evidence only
        else:
            deliver(ev, r)
    digests = state.get("comment_digests") or {}
    for c in snap["issue_comments"]:
        if is_own(c, self_id) or (c.get("body") or "").strip() == BITS_TRIGGER:
            continue
        cid = str(c["id"])
        answered = "issue:" + cid in replied
        ev = review_event("comment_updated" if answered or ("comment:" + cid) in handled
                          else "comment", "comment:" + cid, c)
        digest = _digest(ev["body"])
        # A carried reply with no known digest adopts the first observed body as its
        # baseline; a newer poll must not consume edits merely by observing them.
        if answered and ("comment:" + cid) not in handled and digests.get(cid, digest) == digest:
            version(ev, c)
            if cid not in digests:
                baselines[cid] = digest
            continue
        deliver(ev, c)
        if ev["source"] in versions and cid not in digests:
            baselines[cid] = digest
    return events, untrusted, baselines, open_threads, versions


def decide(state, snap, trusted, now, verify_run=None):
    """The poll decision. Returns {"outcome", "actions", "events", "facts", "untrusted"}.

    outcome: stop (PR closed/merged or cap hit; facts["reason"]), green_done,
    action_needed (events wake the LLM), continue. actions are mechanical steps the CLI
    runs without waking the LLM: ("rerun", run_id) once per GHA run and
    ("trigger_bits", head) once per head. An event is surfaced once (state["surfaced"]),
    so a finding the worker chose not to act on does not re-wake it every poll.
    state also carries previous_heads (heads the session itself replaced). The result
    includes baselines for carried issue replies without an acknowledged version."""
    pr, head = snap["pr"], snap["pr"]["head"]
    out = {"outcome": "continue", "actions": [], "events": [], "facts": {}, "untrusted": [], "baselines": {}}
    if pr["state"] != "open":
        out["outcome"], out["facts"]["reason"] = "stop", "PR merged" if pr.get("merged") else "PR closed"
        return out
    if now >= state["deadline_at"]:
        out["outcome"], out["facts"]["reason"] = "stop", "two-hour cap reached"
        return out
    surfaced = set(state["surfaced"])
    previous = set(state.get("previous_heads") or [])
    events = []

    def surface(ev):
        if ev["key"] not in surfaced:
            events.append(ev)

    if head != state["expected_head"]:
        if head in previous:
            # GitHub can still report the head the session itself just replaced: lag,
            # not a move. Skip the event and every head-specific write this poll.
            out["facts"]["head_lag"] = True
            return out
        surface(_event("head_moved", "head:" + head, head=head, expected=state["expected_head"]))
        out["events"] = events
        out["outcome"] = "action_needed"
        return out  # blocking: the session decides before any head-specific work runs
    # Facts only for the expected head: a lagging or moved head's CI and Bits state
    # must not be recorded as the watched head's.
    ci = ci_summary(snap["check_runs"], snap["statuses"], snap["pr"].get("labels"))
    bits = bits_state(snap["statuses"])
    out["facts"].update(ci=ci["state"], bits=bits, head=head)
    if pr.get("mergeable_state") == "dirty":
        surface(_event("conflict", "conflict:" + head, head=head))
    rerun = set()
    for f in ci["failing"]:
        # `stale` False means the admitting label is proven current; None (unreadable
        # labels) reports red but must not rerun — a rerun re-evaluates the original
        # label event and could re-execute withdrawn coverage. The rollup only
        # nominates candidates: verify_run authorizes the rerun against the run's
        # complete job list, the write's own blast radius.
        if f["kind"] == "gha" and f["run_id"] is not None and f.get("stale") is False \
                and f["run_id"] not in state["retried_runs"] \
                and (verify_run is None or verify_run(f["run_id"])):
            # One rerun per workflow run, and only once the run is finished: GitHub refuses
            # rerun-failed-jobs while any job of the run is still in flight, and a rerun
            # already under way is transient — both stay silent instead of waking the
            # worker. A run id the verify_run check refuses is surfaced, never written.
            if f["run_id"] not in rerun and f["run_id"] not in ci["running_runs"]:
                rerun.add(f["run_id"])
                out["actions"].append(("rerun", f["run_id"], f["name"]))
        else:
            surface(_event("ci_red", "ci:%s@%s" % (f["ident"], head), check=f["name"], ci_kind=f["kind"],
                           run_id=f["run_id"], url=f["url"]))
    if ci["cancelled"] and not ci["failing"] and sorted(ci["pending"]) == sorted(ci["cancelled"]):
        # Only cancelled checks keep CI from green and no newer run replaces them.
        surface(_event("ci_cancelled", "cancelled:" + head, head=head, checks=ci["cancelled"]))
    bits_applies = pr.get("base_ref") == BITS_BASE
    if bits == "failure":
        if bits_applies:
            surface(_event("bits_red", "bits:" + head, head=head))
        else:
            # A failed Bits status inherited from a commit shared with a main-targeted
            # PR does not gate this base; only the trigger action is base-restricted.
            out["facts"]["bits_ignored"] = True
    elif bits_applies and bits in ("pending", "missing") and (ci["state"] == "green" or pr.get("draft")) \
            and head not in state["bits_triggered"] and head not in state.get("bits_rerequested", []):
        # The session's opening request (and a previous run's post) never enters this
        # state: recognize it instead of re-posting. A trigger comment newer than the
        # head's commit date was posted while this head was current, so the head is
        # already requested. A comment older than the head covers only a replaced head,
        # so a push after it still auto-triggers. An unreadable head_date (missing key,
        # clock skew) fails open to a duplicate request, which is cheap.
        head_date = pr.get("head_date") or ""
        opening_requested = head_date and any(
            (c.get("body") or "").strip() == BITS_TRIGGER
            and (c.get("created_at") or "") > head_date
            for c in snap["issue_comments"])
        if not opening_requested:
            out["actions"].append(("trigger_bits", head))

    reviews, out["untrusted"], out["baselines"], open_threads, _ = review_work(state, snap, trusted)
    events.extend(reviews.values())
    ms = pr.get("mergeable_state")
    out["facts"]["open_threads"] = open_threads
    out["events"] = events
    if events:
        out["outcome"] = "action_needed"
    elif ci["state"] == "green" and (not bits_applies or bits == "success") and open_threads == 0 \
            and ms not in ("dirty", "unknown", None) and head == state["expected_head"]:
        out["outcome"] = "green_done"
    return out


def _brief(c):
    user = (c.get("user") or {}).get("login")
    body = re.sub(r"\s+", " ", c.get("body") or "")[:200]
    brief = {"id": c["id"], "author": user, "gist": body}
    if c.get("path"):
        brief.update(path=c["path"], line=c.get("line") or c.get("original_line"))
    return brief


def next_interval(idle_polls):
    return IDLE_POLL_S if idle_polls >= IDLE_AFTER else POLL_S


def render_status(state, now_hhmm):
    """The single status comment: visible line, collapsed run log, italic footer. The
    body is bounded below GitHub's comment limit by dropping the oldest rendered log
    entries; complete notes and facts stay in local state."""
    entries = list(state["run_log"][-LOG_ENTRIES:])
    earlier = len(state["run_log"]) - len(entries)
    f = state.get("facts") or {}
    if state["status"] == "stopped":
        footer = "✅ *stopped %s UTC · %s*" % (state.get("stopped_at", now_hhmm),
                                              (state.get("stop_reason") or "")[:MAX_FACT_CHARS])
    else:
        # The baseline recorded at a fresh start keeps the count run-scoped: `replied`
        # is carried across runs, and a relaunched run answered nothing yet.
        answered = len(state["replied"]) - state.get("replied_baseline", 0)
        footer = "👀 *watching · since %s UTC · CI %s · %d findings answered · Bits %s*" % (
            state["started_hhmm"], f.get("ci", "unknown"), answered, f.get("bits", "unknown"))
    tmpl = ("🐶 **babysit-pr** is watching this PR — CI breakages and mechanical findings are "
            "fixed and pushed automatically; design decisions are always brought to you.\n\n"
            "<details><summary>This run</summary>\n\n@LOG@\n\n</details>\n\n%s\n\n%s" % (footer, SIGNATURE))

    def rendered(log_text):
        return tmpl.replace("@LOG@", log_text)

    def lines():
        out = [_log_line(e) for e in entries]
        if earlier:
            out.insert(0, "- … %d earlier entries" % earlier)
        return "\n".join(out)

    log_text = lines()
    while len(rendered(log_text)) > MAX_COMMENT_CHARS and entries:
        entries.pop(0)  # oldest first; the dropped entries stay complete in state
        earlier += 1
        log_text = lines()
    return rendered(log_text)


def _log_line(e):
    fact = e["fact"] if len(e["fact"]) <= MAX_FACT_CHARS else e["fact"][:MAX_FACT_CHARS - 1] + "…"
    return "- **%s** · %s · %s" % (e["t"], e["tag"], fact)
