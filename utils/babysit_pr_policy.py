# Copyright 2026, Datadog, Inc.
"""Pure policy core of the babysit-pr CLI (utils/babysit-pr.py): no I/O.

CI rollup dedupe, the comment trust gate, the thread census, the per-poll decision
(which mechanical actions run in Python and which events wake the LLM worker) and the
status-comment rendering. The CLI fetches every input, calls these functions, and
performs the returned actions.
"""

import ast
import hashlib
import re

SIGNATURE = "<!-- babysit-pr v1 -->"
BITS_CONTEXT = "bits-review/head"
BITS_TRIGGER = "@datadog review"
# The Bits gate publishes its status only for PRs whose base is main (its publisher
# enumerates pulls?state=open&base=main); other bases must not wait for it.
BITS_BASE = "main"
# Pinned review bots trusted by login (trailing [bot] stripped) besides the Bits gate's
# id allowlist; a login match counts only for user.type == "Bot", so a human account
# registered under one of these names is rejected.
PINNED_BOT_LOGINS = frozenset({"dd-octo-sts", "chatgpt-codex-connector", "scan-build"})
TRUSTED_PERMISSIONS = frozenset({"admin", "maintain", "write"})
GHA_RUN = re.compile(r"/actions/runs/(\d+)(?:/|$)")
# The one CI app whose failing runs the CLI may rerun with the operator's credentials:
# a check's details_url is producer-claimed text, so the run id is only trusted when
# the producing Checks app is GitHub Actions itself.
GHA_APP_SLUG = "github-actions"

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


def _check_key(run):
    """Attempts of one logical check share the producing Checks app, display name and
    workflow: the display name alone is not producer identity (two workflows can publish
    the same check name, and one workflow's newer result must not erase the other's
    failure). The check suite id is deliberately not part of the key for resolved runs:
    a re-triggered workflow publishes a new suite, and a newer run there must supersede
    an older failed one of the same workflow. Runs whose workflow could not be resolved
    fall back to their own suite, so unresolved attempts stay distinct instead of one
    newer success erasing an older unrelated failure."""
    wf = run.get("workflow")
    if not wf:
        wf = str((run.get("check_suite") or {}).get("id") or "")
    return ((run.get("app") or {}).get("id"), run.get("name"), wf)


def dedupe_checks(check_runs):
    """{key: run} keeping, per logical check, an in-flight run over every completed one (a
    pending rerun must never let a stale result drive a verdict), then the newest
    started_at among the remaining candidates; on a tie the earlier entry stays."""
    best = {}
    for run in check_runs:
        key = _check_key(run)
        cur = best.get(key)
        if cur is None:
            best[key] = run
            continue
        rank = (run.get("status") != "completed", run.get("started_at") or "")
        if rank > (cur.get("status") != "completed", cur.get("started_at") or ""):
            best[key] = run
    return best


def ci_summary(check_runs, statuses):
    """{"state": green|red|pending, "failing", "pending", "cancelled", "running_runs"} over
    deduped check runs and commit-status contexts, excluding the Bits context (reported
    separately). A failing entry carries name, kind (gha|gitlab|other), run_id (gha only,
    and only from the GitHub Actions app) and url; running_runs holds the GHA run ids
    with a check still in flight. No observed non-Bits check and no non-Bits status is
    pending, not green: an unregistered provider must not read as all-passing."""
    failing, pending, cancelled, running_runs = [], [], [], set()
    observed = 0
    for key, run in sorted(dedupe_checks(check_runs).items()):
        if key[1] is not None:
            observed += 1
        gha = (run.get("app") or {}).get("slug") == GHA_APP_SLUG
        url = run.get("details_url") or ""
        m = GHA_RUN.search(url) if gha and "github.com" in url else None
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
            failing.append({"name": run.get("name"), "kind": "gha" if gha else "other",
                            "run_id": int(m.group(1)) if m else None, "url": url})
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
            failing.append({"name": ctx, "kind": "gitlab" if ctx.startswith("dd-gitlab/") else "other",
                            "run_id": None, "url": st.get("target_url") or ""})
    if not observed:
        pending.append("ci-not-yet-reported")
    state = "red" if failing else "pending" if pending else "green"
    return {"state": state, "failing": failing, "pending": pending, "cancelled": cancelled,
            "running_runs": running_runs}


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
        return uid in trusted_ids or re.sub(r"\[bot\]$", "", user.get("login") or "") in PINNED_BOT_LOGINS
    if pr_author_id is not None and uid == pr_author_id and uid == self_id:
        return True
    return permission in TRUSTED_PERMISSIONS


def replied_keys(state):
    """Ids the babysitter already answered, namespaced by comment type: GitHub uses
    separate id spaces for reviews, issue comments and inline comments, and a bare
    integer would hide an unanswered item whose id collides across types. Legacy bare
    ints (this PR's own earlier runs) match every namespace with that id."""
    out = set()
    for e in state.get("replied") or []:
        if isinstance(e, int):
            out.update(("inline:%d" % e, "issue:%d" % e, "review:%d" % e))
        else:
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


def decide(state, snap, trusted, now, verify_run=None):
    """The poll decision. Returns {"outcome", "actions", "events", "facts", "untrusted"}.

    outcome: stop (PR closed/merged or cap hit; facts["reason"]), green_done,
    action_needed (events wake the LLM), continue. actions are mechanical steps the CLI
    runs without waking the LLM: ("rerun", run_id) once per GHA run and
    ("trigger_bits", head) once per head. An event is surfaced once (state["surfaced"]),
    so a finding the worker chose not to act on does not re-wake it every poll.
    state additionally carries acked_keys/pending_keys (delivered vs queued event keys),
    previous_heads (heads the session itself replaced) and comment_digests (last seen
    body digest per issue-comment id). trusted(user) answers the trust gate."""
    pr, head = snap["pr"], snap["pr"]["head"]
    out = {"outcome": "continue", "actions": [], "events": [], "facts": {}, "untrusted": []}
    if pr["state"] != "open":
        out["outcome"], out["facts"]["reason"] = "stop", "PR merged" if pr.get("merged") else "PR closed"
        return out
    if now >= state["deadline_at"]:
        out["outcome"], out["facts"]["reason"] = "stop", "two-hour cap reached"
        return out
    surfaced = set(state["surfaced"])
    acked = set(state.get("acked_keys") or [])
    pending_keys = set(state.get("pending_keys") or [])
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
    ci = ci_summary(snap["check_runs"], snap["statuses"])
    bits = bits_state(snap["statuses"])
    out["facts"].update(ci=ci["state"], bits=bits, head=head)
    if pr.get("mergeable_state") == "dirty":
        surface(_event("conflict", "conflict:" + head, head=head))
    rerun = set()
    for f in ci["failing"]:
        if f["kind"] == "gha" and f["run_id"] is not None and f["run_id"] not in state["retried_runs"] \
                and (verify_run is None or verify_run(f["run_id"])):
            # One rerun per workflow run, and only once the run is finished: GitHub refuses
            # rerun-failed-jobs while any job of the run is still in flight, and a rerun
            # already under way is transient — both stay silent instead of waking the
            # worker. A run id the verify_run check refuses is surfaced, never written.
            if f["run_id"] not in rerun and f["run_id"] not in ci["running_runs"]:
                rerun.add(f["run_id"])
                out["actions"].append(("rerun", f["run_id"], f["name"]))
        else:
            surface(_event("ci_red", "ci:%s@%s" % (f["name"], head), check=f["name"], ci_kind=f["kind"],
                           run_id=f["run_id"], url=f["url"]))
    if ci["cancelled"] and not ci["failing"] and sorted(ci["pending"]) == sorted(ci["cancelled"]):
        # Only cancelled checks keep CI from green and no newer run replaces them.
        surface(_event("ci_cancelled", "cancelled:" + head, head=head, checks=ci["cancelled"]))
    bits_applies = pr.get("base_ref") == BITS_BASE
    if bits == "failure":
        surface(_event("bits_red", "bits:" + head, head=head))
    elif bits_applies and bits in ("pending", "missing") and (ci["state"] == "green" or pr.get("draft")) \
            and head not in state["bits_triggered"] and head not in state.get("bits_rerequested", []):
        out["actions"].append(("trigger_bits", head))

    self_id = state.get("self_id")
    pending_reviews = {r["id"] for r in snap["reviews"] if r.get("state") == "PENDING"}
    threads = census(snap["inline_comments"], replied_keys(state), self_id, pending_reviews)
    open_threads = 0
    for tid, t in sorted(threads.items()):
        if t["answered"] or is_own(t["root"], self_id):
            continue
        if not trusted(t["root"].get("user")):
            out["untrusted"].append(_brief(t["root"]))
            continue
        open_threads += 1
        surface(_event("thread", "thread:%d" % tid, body=t["root"].get("body") or "", **_brief(t["root"])))
    for r in snap["reviews"]:
        if r.get("state") == "PENDING":
            continue  # an unsubmitted draft is nobody's published opinion
        if (r.get("body") or r.get("state") == "CHANGES_REQUESTED") and not is_own(r, self_id) \
                and "review:%d" % r["id"] not in replied_keys(state):
            if trusted(r.get("user")):
                surface(_event("review", "review:%d" % r["id"], state=r.get("state"), body=r.get("body") or "",
                               **_brief(r)))
            else:
                out["untrusted"].append(_brief(r))
    digests = state.get("comment_digests") or {}
    rk = replied_keys(state)
    for c in snap["issue_comments"]:
        body = (c.get("body") or "").strip()
        if is_own(c, self_id) or body == BITS_TRIGGER:
            continue
        key = "comment:%d" % c["id"]
        digest = _digest(c.get("body") or "")
        # Digest keys are the id string: the state file round-trips object keys as
        # strings, and mixed int/str keys would break sort_keys on save.
        prev = digests.get(str(c["id"]))
        handled = "issue:%d" % c["id"] in rk or key in acked
        if prev is not None and prev != digest and handled:
            # An edited report the worker already handled (the bot comments this repo
            # PATCHes in place): surface the change for triage without promising a reply.
            # Only a still-trusted author may deliver new content as a trusted event; a
            # bot dropped from the allowlist must not ride its old comment's history.
            if trusted(c.get("user")):
                surface(_event("comment_updated", key + ":u" + digest[:8], body=c.get("body") or "", **_brief(c)))
            else:
                out["untrusted"].append(_brief(c))
            continue
        if handled and prev == digest:
            continue
        if trusted(c.get("user")):
            if key in pending_keys and prev is not None and prev != digest:
                # Edited before delivery: replace the queued event's body, don't queue a
                # second one (the CLI overwrites the inbox entry under the same key).
                events.append(_event("comment", key, body=c.get("body") or "", **_brief(c)))
            else:
                surface(_event("comment", key, body=c.get("body") or "", **_brief(c)))
        else:
            out["untrusted"].append(_brief(c))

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
        footer = "👀 *watching · since %s UTC · CI %s · %d findings answered · Bits %s*" % (
            state["started_hhmm"], f.get("ci", "unknown"), len(state["replied"]), f.get("bits", "unknown"))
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
