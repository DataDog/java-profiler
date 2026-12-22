#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Deterministic driver of the babysit-pr skill (see utils/README.md).

Owns every mechanical step of a PR babysitting run: the shared run state, GitHub REST
polling, the trust gate, CI reruns and Bits triggers, the status comment, the worker's
fix handoff and the parent's apply, push and reply transaction. The LLM worker only
triages the events `wait` returns, fixes code, and drafts replies. Every command prints
one JSON object on stdout.

Exit codes: 0 ok, 1 refused (the JSON says why), 2 usage or environment error,
3 a live run already owns the PR, 4 a handoff awaits the parent.
"""

import argparse
import contextlib
import fcntl
import functools
import hashlib
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
import time
from urllib.parse import urlsplit

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import babysit_pr_policy as policy  # noqa: E402

REPO = os.environ.get("BABYSIT_REPO", "datadog/java-profiler")
GH = os.environ.get("BABYSIT_GH") or (
    "/opt/dogbrew/shims/bin/gh" if os.access("/opt/dogbrew/shims/bin/gh", os.X_OK) else "gh")
CAP_S = 2 * 3600
MAX_ROUNDS = 2
RE_REQUEST_RETRY_LIMIT = 3  # bounded 403 retries for reviewer re-requests, see below
# A worker calls `wait` at least every few minutes while idle but may spend longer on one
# fix; only a heartbeat older than this marks the run dead for a second launcher.
DEAD_AFTER_S = 45 * 60
MAX_WAIT_S = 480  # one wait slice; stays below the 600 s default bash tool timeout
GH_TIMEOUT_S = 60
GIT_TIMEOUT_S = 120
PUSH_TIMEOUT_S = 300
READ_RETRIES = 3
PERMISSION_TTL_S = 60
DENIAL_TTL_S = MAX_WAIT_S + GH_TIMEOUT_S
GITHUB_HOST = "github.com"
REMOTE_SCHEMES = ("https", "ssh", "git", "git+ssh", "ssh+git")
CARRIED = ("bits_triggered", "bits_rerequested", "replied", "retried_runs")
REVIEW_EVENTS = frozenset({"thread", "review", "comment", "comment_updated"})


class Refused(Exception):
    pass


class EnvError(Exception):
    pass


class OutOfTime(EnvError):
    """The wait slice's budget ran out. started tells whether the call reached the
    subprocess, i.e. whether a write may have been applied."""

    def __init__(self, started):
        super().__init__("wait slice budget exhausted")
        self.started = started


# Wall-clock end of the current wait slice, or None outside `wait`. Every subprocess
# attempt is capped at the time left, so one slice cannot overrun the bash tool timeout.
_budget_end = None


# Set while the last status-comment update of this command failed or was skipped.
_status_deferred = False


def emit(obj):
    if _status_deferred:
        obj = dict(obj, status_update="deferred")
    print(json.dumps(obj, indent=1, sort_keys=True))


def sleep(seconds):
    time.sleep(seconds * float(os.environ.get("BABYSIT_SLEEP_SCALE", "1")))


def run(cmd, timeout, retries=1, stdin=None, cwd=None, whole=False, env=None, binary=False, terminal=None):
    """(rc, stdout, stderr). A timeout counts as a failed attempt; after the last attempt
    it raises EnvError so no caller mistakes a hung call for an answer. binary returns
    raw bytes: text mode decodes with errors=replace, which rewrites non-UTF-8 bytes."""
    decode = {} if binary else {"text": True, "errors": "replace"}
    for attempt in range(retries):
        limit = timeout
        if _budget_end is not None:
            left = _budget_end - time.time()
            # whole: a write cut short may or may not have landed, so it starts only
            # with its full timeout left, which also means it is never cut short.
            if left < (timeout if whole else 1):
                raise OutOfTime(started=attempt > 0)
            limit = min(timeout, left)
        try:
            res = subprocess.run(cmd, input=stdin, capture_output=True,
                                 timeout=limit, cwd=cwd, env=env, **decode)
        except subprocess.TimeoutExpired:
            if limit < timeout:
                raise OutOfTime(started=True)
            if attempt + 1 == retries:
                raise EnvError("timed out after %ds: %s" % (timeout, " ".join(cmd[:4])))
        else:
            if res.returncode == 0 or attempt + 1 == retries or (terminal and terminal(res.stderr)):
                return res.returncode, res.stdout, res.stderr
        sleep(2 ** attempt)
    raise AssertionError("unreachable")


def git(*args, timeout=GIT_TIMEOUT_S, check=True, cwd=None):
    rc, out, err = run(["git", *args], timeout, cwd=cwd)
    if check and rc != 0:
        raise Refused("git %s failed: %s" % (args[0], err.strip()))
    return out.strip() if rc == 0 else None


def gh_not_found(stderr):
    return stderr.rstrip().endswith("(HTTP 404)") or stderr.strip() == "gh: HTTP 404"


def gh_api(path, method="GET", payload=None, jq=None, paginate=False, ok404=False):
    """Parsed JSON of one REST call. Reads retry; writes run once, since a retried POST
    that timed out after the server applied it would post twice."""
    cmd = [GH, "api", "-X", method, "-H", "Accept: application/vnd.github+json", path]
    if paginate:
        cmd.append("--paginate")
    if jq:
        cmd += ["--jq", jq]
    if payload is not None:
        cmd += ["--input", "-"]
    rc, out, err = run(cmd, GH_TIMEOUT_S, retries=READ_RETRIES if method == "GET" else 1,
                       stdin=json.dumps(payload) if payload is not None else None, whole=method != "GET",
                       terminal=gh_not_found if ok404 else None)
    if rc != 0:
        if ok404 and gh_not_found(err):
            return None
        raise EnvError("gh api %s %s failed: %s" % (method, path, err.strip()[:300]))
    if jq:
        return [json.loads(line) for line in out.splitlines() if line.strip()]
    return json.loads(out) if out.strip() else None


# ---- state -------------------------------------------------------------------------

def state_dir():
    common = git("rev-parse", "--path-format=absolute", "--git-common-dir")
    d = os.path.join(common, "babysit-pr")
    os.makedirs(d, exist_ok=True)
    return d


@contextlib.contextmanager
def locked(pr, budget_end=None):
    """(load, save) under an exclusive flock shared by every worktree of the clone.
    With a budget end, acquisition counts against it: a concurrent push-and-reply can
    hold the lock across a push and several GitHub calls, and a wait that blocked on
    the lock would overrun its slice instead of returning JSON."""
    d = state_dir()
    path = os.path.join(d, "pr-%d.json" % pr)
    with open(os.path.join(d, "pr-%d.lock" % pr), "w") as lock:
        if budget_end is None:
            fcntl.flock(lock, fcntl.LOCK_EX)
        else:
            while True:
                try:
                    fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
                    break
                except BlockingIOError:
                    remaining = budget_end - time.time()
                    if remaining <= 0:
                        raise OutOfTime(started=False)
                    time.sleep(min(0.1, remaining))
        box = {}
        try:
            with open(path) as f:
                box["state"] = json.load(f)
            # perm_cache is keyed by account id; JSON round-trips dict keys to strings,
            # and the next sort_keys save would crash on mixed int/str keys. Normalize
            # once at load so legacy int keys cannot linger.
            st = box["state"]
            if st and "perm_cache" in st:
                st["perm_cache"] = {str(k): v for k, v in st["perm_cache"].items()}
        except FileNotFoundError:
            box["state"] = None

        def save(st):
            fd, tmp = tempfile.mkstemp(dir=d, prefix=".pr-%d." % pr)
            with os.fdopen(fd, "w") as f:
                json.dump(st, f, indent=1, sort_keys=True)
            os.replace(tmp, path)
            box["state"] = st
        yield box, save


def require(box, pr):
    if box["state"] is None:
        raise Refused("no babysit run recorded for PR %d; run start first" % pr)
    return box["state"]


def hhmm(t=None):
    return time.strftime("%H:%M", time.gmtime(t if t is not None else time.time()))


def log(st, tag, fact):
    st["run_log"].append({"t": hhmm(), "tag": tag, "fact": fact})


def status_run_tag(st):
    return "<!-- babysit-pr run:%s -->" % (st.get("run_id") or "none")


def publish_status(st):
    # The run tag goes before the signature so is_own (body ends with SIGNATURE) still
    # recognizes our own status comments.
    body = policy.render_status(st, hhmm()) + "\n\n" + status_run_tag(st) + "\n" + policy.SIGNATURE
    if st.get("status_comment_id"):
        if gh_api("repos/%s/issues/comments/%d" % (REPO, st["status_comment_id"]), "PATCH",
                  {"body": body}, ok404=True) is not None:
            return
        st["status_comment_id"] = None  # deleted: post a new one instead of failing forever
    if not st.get("status_comment_id"):
        # An earlier POST may have landed while its response was lost: take over that
        # comment for this run id instead of posting a duplicate watcher notice.
        for c in gh_api("repos/%s/issues/%d/comments" % (REPO, st["pr"]), jq=".[]", paginate=True):
            if status_run_tag(st) in (c.get("body") or "") \
                    and (c.get("user") or {}).get("id") == st.get("self_id"):
                # Adopt only on a successful update: a stale id would skip the POST.
                if gh_api("repos/%s/issues/comments/%d" % (REPO, c["id"]), "PATCH",
                          {"body": body}, ok404=True) is not None:
                    st["status_comment_id"] = c["id"]
                    return
                break
        st["status_comment_id"] = st.get("status_comment_id") or \
            gh_api("repos/%s/issues/%d/comments" % (REPO, st["pr"]), "POST", {"body": body})["id"]


def literal_endpoint(url):
    # Git can rewrite a URL again when we pass it literally. Refuse a matching
    # rewrite so the read probe and the push use the endpoint we validated.
    rc, out, err = run(["git", "config", "--null", "--get-regexp",
                        r"^url\..*\.(insteadof|pushinsteadof)$"], GIT_TIMEOUT_S)
    if rc not in (0, 1):
        raise EnvError("cannot check Git URL rewrites: " + err.strip())
    if any(url.startswith(entry.partition("\n")[2]) for entry in out.split("\0") if entry):
        raise EnvError("Git would rewrite the resolved URL; configure a direct remote endpoint")
    return url


def push_destination(st):
    """Resolve the one effective push URL; use that same endpoint for the tip probe."""
    urls = (git("remote", "get-url", "--all", "--push", st["remote"], check=False) or "").splitlines()
    if len(urls) != 1:
        raise EnvError("remote %s has %d push URLs; a handoff push needs exactly one"
                       % (st["remote"], len(urls)))
    return literal_endpoint(urls[0])


def remote_url_parts(url):
    """(host, path) of a network remote URL, (None, path) of a local one, or None for any
    other form. Git reads a colon before the first slash as scp-like [user@]host:path."""
    if url.startswith("file://"):
        return None, urlsplit(url).path
    if "://" in url:
        parsed = urlsplit(url)
        if parsed.scheme not in REMOTE_SCHEMES:
            return None
        try:
            parsed.port  # a non-numeric port is no URL git can reach
        except ValueError:
            return None
        return parsed.hostname or "", parsed.path
    colon, slash = url.find(":"), url.find("/")
    if colon > 0 and (slash < 0 or colon < slash):
        return url[:colon].rsplit("@", 1)[-1], url[colon + 1:]
    return None, url


def remote_hosts_repo(url, full_name):
    """True when url names full_name on GITHUB_HOST; owner and repository names compare
    case-insensitively, like GitHub's. A local path carries no repository identity and
    passes only when it exists and BABYSIT_ALLOW_LOCAL_REMOTE=1 (the tests' fixtures)."""
    parts = remote_url_parts(url)
    if parts is None:
        return False
    host, path = parts
    if host is None:
        return os.environ.get("BABYSIT_ALLOW_LOCAL_REMOTE") == "1" and os.path.exists(path)
    if host.lower() != GITHUB_HOST:
        return False
    path = path.strip("/")
    if path.endswith(".git"):
        path = path[:-len(".git")]
    return not full_name or path.lower() == full_name.lower()


def trusted_remote(st):
    """Return the base remote name and its verified fetch endpoint."""
    remotes = git("remote").split()
    base_repo = st.get("base_repo")
    if not base_repo:
        raise EnvError("the PR base repository is unknown; cannot establish a trusted source")
    hosts = []
    for remote in remotes:
        urls = (git("remote", "get-url", "--all", remote, check=False) or "").splitlines()
        if len(urls) == 1 and remote_hosts_repo(urls[0], base_repo):
            hosts.append((remote, urls[0]))
    if len(hosts) == 1:
        remote, url = hosts[0]
        return remote, literal_endpoint(url)
    raise EnvError("no unique remote with one fetch URL names the base repository %s among %s; "
                   "fix the checkout's remotes before starting the run" % (base_repo, ", ".join(remotes)))


def trusted_branch(st):
    """The base repository's default branch, the only ref trust-gating code and policy
    are read from: a PR author picks the PR's base ref, and a branch they can push to
    must never decide which bots and markers are trusted."""
    if not st.get("trusted_branch"):
        branch = (gh_api("repos/%s" % REPO) or {}).get("default_branch")
        if not branch:
            raise EnvError("cannot resolve the default branch of %s (the trust gate fails "
                           "closed without it)" % REPO)
        st["trusted_branch"] = branch
    return st["trusted_branch"]


def fetch_branch(st, branch):
    """Freshly fetch branch from the trusted remote and return its commit. A stale local
    remote-tracking ref would keep trusting a bot id revoked there."""
    remote, endpoint = trusted_remote(st)
    rc, _, err = run(["git", "fetch", "-q", "--no-tags", endpoint,
                      "+refs/heads/%s:refs/remotes/%s/%s" % (branch, remote, branch)],
                     GIT_TIMEOUT_S)
    if rc != 0:
        raise EnvError("cannot refresh %s/%s (the trust gate fails closed without it): %s"
                       % (remote, branch, err.strip()))
    return remote, git("rev-parse", "refs/remotes/%s/%s" % (remote, branch))


def fetch_trusted_rev(st):
    return fetch_branch(st, trusted_branch(st))[1]


def trusted_source(path, rev):
    """The trusted revision's copy of path. The checkout may be an untrusted branch, so a
    missing file is an error, never a fallback to the checkout's copy."""
    rc, out, err = run(["git", "show", rev + ":" + path], GIT_TIMEOUT_S)
    if rc != 0:
        raise EnvError("cannot read %s from %s: %s" % (path, rev[:9], err.strip()))
    return out


@functools.lru_cache(maxsize=1)
def scope_guard():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "babysit-scope-guard.py")
    spec = importlib.util.spec_from_file_location("babysit_scope_guard", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def allowlist():
    return scope_guard().ALLOWLIST


def source_dirs():
    """The scan roots for ignored untracked sources, derived from the scope guard's
    canonical source-root list — one source of truth for the fix universe."""
    return tuple(sorted(set(scope_guard().SOURCE_ROOTS)))


def check_files(files, scope):
    outside = [f for f in files if not allowlist().match(f)]
    if outside:
        raise Refused("files outside the source/test allowlist (the parent session's, "
                      "never the worker's): %s" % ", ".join(outside))
    undeclared = [f for f in files if f not in scope]
    if undeclared:
        raise Refused("files not in the declared scope: %s" % ", ".join(undeclared))


# ---- commands ----------------------------------------------------------------------

def cmd_worktree(a):
    """Create an isolated worker worktree at the head GitHub reports. Branch name and
    directory arrive as argv, never interpolated into a shell command, and each launch
    gets a unique branch so a relaunch cannot collide with the previous one."""
    pr = gh_api("repos/%s/pulls/%d" % (REPO, a.pr))
    if pr["state"] != "open":
        raise Refused("PR %d is %s" % (a.pr, "merged" if pr.get("merged") else "closed"))
    head = pr["head"]["sha"]
    if head != a.head:
        raise Refused("PR head changed; verify the new revision before creating a worker worktree")
    base = pr["head"]["ref"]
    base_repo = ((pr.get("base") or {}).get("repo") or {}).get("full_name")
    _, endpoint = trusted_remote({"base_repo": base_repo})
    if os.path.exists(a.dir) and os.listdir(a.dir):
        raise Refused("worktree directory %s exists and is not empty" % a.dir)
    for attempt in range(100):
        candidate = "%s-babysit-%s" % (base, os.urandom(3).hex())
        if run(["git", "check-ref-format", "--branch", candidate], GIT_TIMEOUT_S)[0] == 0 \
                and run(["git", "show-ref", "--verify", "--quiet", "refs/heads/" + candidate],
                        GIT_TIMEOUT_S)[0] != 0:
            break
    else:
        raise EnvError("could not find a free worker branch name")
    # The head the API reports may not exist locally (a fork PR, an adopted head after a
    # rebase): fetch the PR's head ref from the base repository, which mirrors every
    # pull request head under refs/pull/<n>/head.
    rc, _, err = run(["git", "fetch", "-q", "--no-tags", endpoint, "refs/pull/%d/head" % a.pr],
                     GIT_TIMEOUT_S)
    if rc != 0 or run(["git", "cat-file", "-e", head + "^{commit}"], GIT_TIMEOUT_S)[0] != 0:
        raise Refused("PR head %s is not fetchable from %s: %s"
                      % (head[:9], base_repo, err.strip()[-200:]))
    rc, _, err = run(["git", "worktree", "add", "-b", candidate, a.dir, head], GIT_TIMEOUT_S)
    if rc != 0:
        raise Refused("git worktree add failed: %s" % err.strip()[-500:])
    # Bind the run only after the worktree exists: a failed launch must not leave the
    # run pointing at a directory that was never created, which would refuse the
    # still-valid previous worker's writes.
    with locked(a.pr) as (box, save):
        st = box["state"]
        if st is not None:
            # A worker left behind by a relaunch runs from a stale worktree and must
            # not keep submitting work for the run.
            st["worker_dir"] = os.path.realpath(a.dir)
            save(st)
    emit({"result": "created", "dir": a.dir, "branch": candidate, "head": head})
    return 0


def cmd_start(a):
    pr = gh_api("repos/%s/pulls/%d" % (REPO, a.pr))
    if pr["state"] != "open":
        raise Refused("PR %d is %s" % (a.pr, "merged" if pr.get("merged") else "closed"))
    now = time.time()
    with locked(a.pr) as (box, save):
        st = box["state"]
        if st and st["status"] == "running" and now - st["heartbeat_at"] < DEAD_AFTER_S:
            emit({"result": "live", "heartbeat_age_s": int(now - st["heartbeat_at"])})
            return 3
        if st and (st["status"] == "waiting_parent"
                   or (st["status"] == "stopped" and (push_pending(st) or st.get("pending_handoff")))):
            # A stopped run with any pending handoff (parked push, or a staged fix /
            # decision / rebase) is not fresh: rebuilding the state would silently
            # discard the worker's tree and drafted replies. Handle it first.
            emit({"result": "handoff_pending", "handoff": st["pending_handoff"]})
            return 4
        fresh = st is None or st["status"] == "stopped"
        reuse = None
        run_id = (st or {}).get("run_id")
        if fresh and st and st.get("status_dirty"):
            publish(st, save)  # flip the previous run's comment to stopped first
            # Still dirty: the new run takes over that comment rather than leave it stale.
            reuse = st["status_comment_id"] if st.get("status_dirty") else None
        if fresh:
            # A fresh run owns a fresh run id: an ambiguous status-comment creation is
            # recovered by the id embedded in the comment body, not by guessing.
            run_id = os.urandom(8).hex()
            carried = {k: (st or {}).get(k, []) for k in CARRIED}
            branch = pr["head"]["ref"]
            remote = git("config", "branch.%s.remote" % branch, check=False) or "origin"
            # Bind the push destination to the PR's head repository: a fork and the base
            # repo can share a branch name and tip, and the lease would then succeed on
            # the wrong repository while the replies claim a fix that never landed there.
            st = dict(carried, pr=a.pr, branch=branch, base=pr["base"]["ref"],
                      base_repo=((pr.get("base") or {}).get("repo") or {}).get("full_name"),
                      trusted_branch=((pr.get("base") or {}).get("repo") or {}).get("default_branch"),
                      # A deleted fork reports head.repo as null, not missing: the `or {}`
                      # after the get keeps `start` on the one-JSON contract.
                      head_repo=((pr.get("head") or {}).get("repo") or {}).get("full_name"),
                      remote=remote,
                      parent_checkout=git("rev-parse", "--show-toplevel"),
                      self_id=gh_api("user")["id"], started_at=now, started_hhmm=hhmm(now),
                      deadline_at=now + CAP_S, fix_rounds_used=0, expected_head=pr["head"]["sha"],
                      status_comment_id=reuse, run_log=[], surfaced=[], inbox={}, untrusted={},
                      perm_cache={}, comment_digests={}, previous_heads=[], adopted_heads=[], facts={},
                      idle_polls=0, next_poll_at=0, pushed=[], flags=[], pending_handoff=None, acked={},
                      # `replied` is carried across runs; the baseline keeps the status
                      # footer's "findings answered" count scoped to this run.
                      replied_baseline=len((st or {}).get("replied") or []), run_id=run_id)
            log(st, "started", "head `%s`" % st["expected_head"][:9])
            # The default tracking remote is only a guess; validate that it actually
            # pushes to the PR's head repository before the run can ever use it.
            dest = push_destination(st)
            if not st.get("head_repo") or not remote_hosts_repo(dest, st["head_repo"]):
                # The push URL itself can carry embedded credentials; only the remote
                # name and the expected repository belong in the error transcript.
                raise EnvError("remote %s does not push to the PR head repo %s; fix the "
                               "checkout's remote before starting the run"
                               % (st["remote"], st.get("head_repo")))
        else:
            st["parent_checkout"] = git("rev-parse", "--show-toplevel")
            log(st, "resumed", "worker relaunched on `%s`" % st["expected_head"][:9])
        # Refresh the trusted branch on every start: a stale local remote-tracking ref
        # would keep trusting a bot id revoked on the default branch.
        fetch_trusted_rev(st)
        # Saved before the status-comment POST, with heartbeat 0: if this process dies
        # mid-POST, the next start resumes this run with its deadline.
        st["status"], st["heartbeat_at"] = "running", 0
        publish(st, save)
        st["heartbeat_at"] = now
        save(st)
    try:
        dirty = git("status", "--porcelain", "--untracked-files=no")
        warning = "parent checkout has uncommitted changes" if dirty else None
    except EnvError:  # advisory only: the run is already live and owned by this process
        warning = "parent checkout state could not be probed"
    emit({"result": "started" if fresh else "resumed", "branch": st["branch"],
          "expected_head": st["expected_head"], "deadline_at": int(st["deadline_at"]),
          "fix_rounds_left": MAX_ROUNDS - st["fix_rounds_used"],
          "warning": warning})
    return 0


def snapshot(pr_number):
    pr = gh_api("repos/%s/pulls/%d" % (REPO, pr_number))
    head = pr["head"]["sha"]
    base = "repos/%s/" % REPO
    return {
        "pr": {"state": pr["state"], "merged": pr.get("merged"), "head": head,
               "mergeable_state": pr.get("mergeable_state"), "draft": pr.get("draft"),
               "author": pr["user"]["login"], "author_id": pr["user"]["id"],
               "base_ref": (pr.get("base") or {}).get("ref"),
               # A missing labels key is an unreadable list (None), not an empty one:
               # staleness of opt-in checks stays unknown and their reruns refuse.
               "labels": sorted(l["name"] for l in pr["labels"])
                         if isinstance(pr.get("labels"), list) else None},
        "check_runs": gh_api(base + "commits/%s/check-runs?per_page=100" % head,
                             jq=".check_runs[]", paginate=True),
        "statuses": gh_api(base + "commits/%s/status?per_page=100" % head,
                           jq=".statuses[]", paginate=True),
        **review_snapshot(pr_number),
    }


def review_snapshot(pr_number):
    """Read every review source, or raise without reporting an empty snapshot."""
    base = "repos/%s/" % REPO
    return {
        "inline_comments": gh_api(base + "pulls/%d/comments?per_page=100" % pr_number,
                                  jq=".[]", paginate=True),
        "reviews": gh_api(base + "pulls/%d/reviews?per_page=100" % pr_number, jq=".[]", paginate=True),
        "issue_comments": gh_api(base + "issues/%d/comments?per_page=100" % pr_number,
                                 jq=".[]", paginate=True),
    }


def make_trusted(st, author_id):
    rev = fetch_trusted_rev(st)  # fresh: a stale ref would keep a revoked bot trusted
    ids = policy.parse_trusted_bot_ids(trusted_source(".github/scripts/bits_review_gate_policy.py", rev))
    if not ids:  # an empty set would silently demote every Bits finding to untrusted
        raise EnvError("no TRUSTED_BOT_IDS literal in %s's bits_review_gate_policy.py"
                       % trusted_branch(st))

    self_id = st.get("self_id")
    observed = {}

    def trusted(user):
        if not isinstance(user, dict):
            return False
        uid, login = user.get("id"), user.get("login")
        permission = None
        if uid is not None and login and user.get("type") != "Bot" and not uid == self_id == author_id:
            key = str(uid)
            if key not in observed:
                checked = st["perm_cache"].get(key)
                if not isinstance(checked, dict) or checked.get("login") != login or time.time() >= checked["until"]:
                    res = gh_api("repos/%s/collaborators/%s/permission" % (REPO, login), ok404=True) or {}
                    ru = res.get("user") or {}
                    # A reused login must never authorize the old account. Cache a
                    # denial too, so an interrupted poll doesn't repeat every 404.
                    permission = res.get("permission") if (ru.get("id"), ru.get("login")) == (uid, login) else None
                    ttl = PERMISSION_TTL_S if permission in policy.TRUSTED_PERMISSIONS else DENIAL_TTL_S
                    checked = {"login": login, "permission": permission, "until": time.time() + ttl}
                    st["perm_cache"][key] = checked
                observed[key] = checked["permission"]
            permission = observed[key]
        return policy.trust_of(user, author_id, self_id, permission, ids)
    return trusted


def require_worker_checkout(st):
    """A relaunch rebinds the run to a fresh worktree; a replaced worker running from
    its old checkout must not keep submitting work (its tree no longer matches the
    head the run watches)."""
    bound = st.get("worker_dir")
    # Only the worker-owned phase binds the checkout: the session posts decision
    # replies from its own checkout while the run waits in waiting_parent.
    if bound and st["status"] == "running" \
            and os.path.realpath(git("rev-parse", "--show-toplevel")) != bound:
        raise Refused("this checkout is not the run's current worker worktree; a replaced "
                      "worker must exit")


def require_active(st, kinds=("running",)):
    """Gate for worker write commands: replies, Bits re-requests and handoff staging
    mutate the public PR only from a live run inside its cap. `kinds` extends the
    accepted states: the session posts decision replies after the worker exited and
    the run sits in waiting_parent."""
    if st["status"] not in kinds:
        raise Refused("the run is %s; writes are accepted only from %s"
                      % (st["status"], " or ".join(kinds)))
    if time.time() >= st["deadline_at"]:
        raise Refused("the run's two-hour cap is reached; the next wait stops the run")
    require_worker_checkout(st)


def current_branch_ref():
    """The full refs/heads/ name of HEAD, or None detached. Full refs avoid a tag
    shadowing the branch name in ref comparisons."""
    ref = git("symbolic-ref", "-q", "HEAD", check=False)
    return ref if ref and ref.startswith("refs/heads/") else None


def ensure_worker_marker(st):
    """The worker worktree's running marker (scope []) keeps .githooks/pre-push
    fail-closed: a direct push from the worktree is refused. The worker never pushes."""
    top = git("rev-parse", "--show-toplevel")
    ref = current_branch_ref()
    if top == st["parent_checkout"] or not ref:
        return
    if git("rev-parse", "HEAD") != st["expected_head"]:
        raise Refused("worker worktree is not on the babysat head %s; check it out there "
                      "or relaunch the worker first" % st["expected_head"][:9])
    path = os.path.join(top, "build", "babysit-pr-%d.json" % st["pr"])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=os.path.dirname(path))
    with os.fdopen(fd, "w") as f:
        json.dump({"pr": st["pr"], "branch": ref[len("refs/heads/"):], "status": "running", "scope": []}, f)
    os.replace(tmp, path)


def poll_once(pr_number, run_id, budget_end=None):
    """Read and project under one lock so a concurrent poll or adoption cannot
    publish an older snapshot over the state it just accepted."""
    read_at = time.time()
    snap = snapshot(pr_number)  # network reads stay outside the state lock
    with locked(pr_number, budget_end) as (box, save):
        st = require(box, pr_number)
        if st["run_id"] != run_id or st["status"] != "running":
            return {"outcome": st["status"]} if st["status"] != "running" else None
        now = time.time()
        st["heartbeat_at"] = now
        if now >= st["deadline_at"]:
            return {"outcome": "stop", "summary": finish(st, "two-hour cap reached", save)}
        if st.get("snapshot_at", 0) > read_at:
            return None  # a concurrent poll already applied a newer snapshot
        st.setdefault("comment_digests", {})
        st.setdefault("previous_heads", [])
        st.setdefault("adopted_heads", [])
        # A force-push back to a decided head replays as lag while the PR view catches
        # up: previous_heads holds heads the session replaced itself (by push or by
        # adoption) and empties once the lag window closes; adopted_heads persistently
        # holds every head the session adopted through resolve-handoff --adopt-head, so
        # a return to an externally adopted head is still caught after that clear. Only
        # a decision the session already took can be stale: a move the worker acked but the
        # session has not adopted yet is still the pending decision, and voiding it
        # would re-deliver it every poll. The branch ref decides: a tip at the reported
        # head is a real return — void the stale decision and re-surface; any other tip
        # (the expected head, or a third head the PR view has not caught up to) is lag,
        # and the decision stays until the branch ref confirms the head it belongs to.
        # The tip is read through push_tip: only the exact ref of the PR's head
        # repository is evidence, never a lookalike ref ending in the same name.
        moved = snap["pr"]["head"]
        if moved != st["expected_head"] and (moved in st["previous_heads"]
                                             or ("head:" + moved in st["surfaced"]
                                                 and moved in st["adopted_heads"])):
            try:
                _, tip = push_tip(st)
            except (EnvError, Refused):
                tip = None  # an unresolvable push endpoint proves nothing: keep the lag treatment
            if tip == moved:
                if moved in st["previous_heads"]:
                    st["previous_heads"].remove(moved)
                # The re-surfaced move is a new pending decision: until the session adopts
                # the head again, its ack must not void it.
                if moved in st["adopted_heads"]:
                    st["adopted_heads"].remove(moved)
                if "head:" + moved in st["surfaced"]:
                    st["surfaced"].remove("head:" + moved)
                st["acked"].pop("head:" + moved, None)
        # resolve-handoff --adopt-head adopts the live PR head even when the worker never
        # acknowledged its move (no head: marker in surfaced). A return to such a head
        # after the lag window closed is delivered by this poll as a fresh decision, so
        # it leaves adopted_heads now, as the void above does: otherwise the worker's ack
        # of that fresh delivery would look like a stale decision to the next poll's
        # probe and re-deliver the same move.
        if (snap["pr"]["state"] == "open" and moved != st["expected_head"]
                and moved in st["adopted_heads"] and moved not in st["previous_heads"]
                and "head:" + moved not in st["surfaced"]):
            st["adopted_heads"].remove(moved)

        runs_seen = {}

        def verify_run(run_id):
            # A details_url-supplied run id may point anywhere; the rerun write happens
            # only for a finished GitHub Actions run of exactly the commit being polled.
            # A cancelled run stays refused: its concurrency group superseded it, and
            # rerunning it would cancel the live run.
            if run_id not in runs_seen:
                res = gh_api("repos/%s/actions/runs/%d" % (REPO, run_id), ok404=True)
                ok = bool(res) and res.get("head_sha") == snap["pr"]["head"] \
                    and res.get("status") == "completed" and res.get("conclusion") != "cancelled"
                if ok:
                    # rerun-failed-jobs re-enters the failed run's concurrency groups:
                    # a newer queued or in-flight run of the same workflow on this head
                    # holds them, and the rerun would cancel it. In-flight runs are read
                    # per status (the runs endpoint takes one status per call); unknown
                    # state refuses — the retry stays unconsumed for the next poll.
                    in_flight = []
                    for status in ("queued", "in_progress"):
                        # The runs endpoint answers {total_count, workflow_runs}: select
                        # the runs array, not .[] (which also yields the count).
                        in_flight += gh_api(
                            "repos/%s/actions/runs?head_sha=%s&status=%s&per_page=100"
                            % (REPO, snap["pr"]["head"], status), jq=".workflow_runs[]") or []
                    ok = policy.rerun_safe(res, in_flight, pr_number, snap["pr"]["head"])
                if ok:
                    # The write re-executes the run's rerunnable job set, each job gated
                    # on the original event's label snapshot; authorization reads that
                    # set from its own source, paginated (a >100-job run truncates to
                    # page one) and widened past `failure` — timed-out and cancelled
                    # jobs re-execute too, and over-approximating the rerun set only
                    # fails closed. A missing or malformed job list refuses.
                    jobs = gh_api("repos/%s/actions/runs/%d/jobs?per_page=100" % (REPO, run_id),
                                  jq=".jobs[]", paginate=True, ok404=True)
                    if isinstance(jobs, list) and all(isinstance(j, dict) and isinstance(j.get("name"), str)
                                                      for j in jobs):
                        ok = policy.rerun_authorized(
                            [j["name"] for j in jobs
                             if j.get("conclusion") not in ("success", "skipped")],
                            snap["pr"].get("labels"))
                    else:
                        ok = False
                runs_seen[run_id] = ok
            return runs_seen[run_id]

        # Workflow IDs, not names or suites, identify separate workflow files.
        workflow_ids = st.setdefault("workflow_ids", {})
        for run in snap["check_runs"]:
            if (run.get("app") or {}).get("slug") != policy.GHA_APP_SLUG:
                continue
            m = policy.GHA_RUN.search(run.get("details_url") or "") \
                if "github.com" in (run.get("details_url") or "") else None
            if not m:
                continue
            rid = int(m.group(1))
            if str(rid) not in workflow_ids:
                res = gh_api("repos/%s/actions/runs/%d" % (REPO, rid), ok404=True) or {}
                workflow_ids[str(rid)] = res.get("workflow_id")
                # Checkpoint progress so the next wait can finish a budgeted scan.
                save(st)
            run["workflow_id"] = workflow_ids[str(rid)]

        try:
            d = policy.decide(st, snap, make_trusted(st, snap["pr"]["author_id"]), now,
                              verify_run=verify_run)
        except OutOfTime:
            # The permission lookups done so far are in st: save them so the next slice
            # resumes the scan instead of re-fetching the same first commenters.
            save(st)
            raise
        # Commit the projection, its baselines and the observed head together. A later
        # action may checkpoint and fail before the poll updates its delivery deadline.
        st["snapshot_at"] = read_at
        projected = {ev["key"]: ev for ev in d["events"]}
        changed = st["inbox"] != projected
        if d["outcome"] != "stop":
            st["inbox"] = projected
        st["polled_head"] = snap["pr"]["head"]
        # The branch tip is confirmed at the expected head: the lag window for any
        # earlier session-replaced head is closed. Without this, a force-push back
        # to an old head would read as lag forever and suppress every event on the
        # restored branch.
        if st["polled_head"] == st["expected_head"] and st.get("previous_heads"):
            st["previous_heads"] = []
            save(st)
        st["comment_digests"].update(d["baselines"])
        if time.time() >= st["deadline_at"]:
            return {"outcome": "stop", "summary": finish(st, "two-hour cap reached", save)}
        for u in d["untrusted"]:
            st["untrusted"][str(u["id"])] = u
        for act in d["actions"]:
            if time.time() >= st["deadline_at"]:
                # The snapshot was read before the cap; the write would land after it.
                # The failing check stays red and the next wait stops the run.
                break
            if act[0] == "rerun":
                # The snapshot (and verify_run) authorized the rerun against the head it
                # read; a push since then supersedes it. The rerun re-enters the per-PR
                # cancel-in-progress concurrency group, so a retry of the old head's run
                # would cancel CI for the new one: re-read the live PR first. The retry
                # stays unconsumed — the next poll sees the move. The read runs under the
                # slice budget like every other call of the poll; a read the budget cut
                # short or that failed is a skipped rerun, never an aborted poll: the
                # projection committed above must still be saved.
                if budget_end is not None and time.time() >= budget_end:
                    log(st, "CI", "retry of %s (run %d) skipped: wait slice budget exhausted"
                        % (act[2], act[1]))
                    break
                try:
                    pr_now = gh_api("repos/%s/pulls/%d" % (REPO, pr_number))
                except EnvError as e:
                    log(st, "CI", "retry of %s (run %d) skipped: live PR re-read failed (%s)"
                        % (act[2], act[1], "budget exhausted" if isinstance(e, OutOfTime) else e))
                    if isinstance(e, OutOfTime):
                        break  # the slice is spent: every later write would be cut short too
                    continue
                if time.time() >= st["deadline_at"]:
                    break
                if pr_now["state"] != "open" or pr_now["head"]["sha"] != snap["pr"]["head"]:
                    log(st, "CI", "retry of %s (run %d) skipped: PR %s at `%s`"
                        % (act[2], act[1], pr_now["state"], pr_now["head"]["sha"][:9]))
                    continue
                # Saved before the POST: a failed or interrupted rerun must not become one
                # rerun per poll. "already running" or an unsent request: GitHub did nothing.
                st["retried_runs"].append(act[1])
                save(st)
                try:
                    gh_api("repos/%s/actions/runs/%d/rerun-failed-jobs" % (REPO, act[1]), "POST")
                except EnvError as e:
                    unsent = isinstance(e, OutOfTime) and not e.started
                    if not unsent and "already running" not in str(e):
                        raise
                    st["retried_runs"].remove(act[1])
                    save(st)
                    if unsent:
                        raise
                    continue
                changed = True
                log(st, "retried", "%s (run %d)" % (act[2], act[1]))
            else:
                # Recorded after the POST: a duplicate @datadog review is cheap, a lost one
                # stalls the run until the cap. The snapshot drove this action; re-read the
                # PR so the request cannot fire for a head the PR abandoned meanwhile.
                pr_now = gh_api("repos/%s/pulls/%d" % (REPO, pr_number))
                # The cap was checked before the re-read; the write is re-guarded after
                # it, because the read itself consumed time.
                if time.time() >= st["deadline_at"]:
                    break
                if pr_now["state"] != "open" or pr_now["head"]["sha"] != act[1]:
                    # The projection only emits actions for the snapshot head, which is
                    # the expected head; the re-read against the live PR is the check
                    # that can actually fail here.
                    log(st, "Bits", "trigger skipped: head moved to `%s`" % pr_now["head"]["sha"][:9])
                    continue
                gh_api("repos/%s/issues/%d/comments" % (REPO, pr_number), "POST",
                       {"body": policy.BITS_TRIGGER})
                st["bits_triggered"].append(act[1])
                changed = True
                log(st, "Bits", "review requested on `%s`" % act[1][:9])
                save(st)
        for key in ("ci", "bits"):
            if d["facts"].get(key) and d["facts"][key] != st["facts"].get(key):
                changed = True
                log(st, "CI" if key == "ci" else "Bits", "%s on `%s`" % (d["facts"][key], snap["pr"]["head"][:9]))
        st["facts"].update(d["facts"])
        st["idle_polls"] = 0 if changed else st["idle_polls"] + 1
        st["next_poll_at"] = now + policy.next_interval(st["idle_polls"])
        if any(e["kind"] in REVIEW_EVENTS for e in st["inbox"].values()):
            # Do not deliver a queued review past the expiry of a cached grant.
            grants = (entry["until"] for entry in st["perm_cache"].values() if isinstance(entry, dict)
                      and entry["permission"] in policy.TRUSTED_PERMISSIONS and entry["until"] > now)
            st["next_poll_at"] = min(now + PERMISSION_TTL_S, min(grants, default=st["next_poll_at"]))
        # Inbox events still need the worker; reviews and comments are not open_threads.
        if d["outcome"] == "stop" or (d["outcome"] == "green_done" and not st["inbox"]):
            reason = d["facts"].get("reason") or "CI green, Bits passed, threads answered"
            summary = finish(st, reason, save)
            return {"outcome": d["outcome"], "summary": summary}
        if changed or st.get("status_dirty"):
            publish(st, save)
        else:
            save(st)
        return inbox_result(st)


def inbox_result(st):
    """Deliver only the head-move decision while the observed head differs."""
    observed = st.get("polled_head", st["expected_head"])
    if observed == st["expected_head"]:
        events = [e for e in st["inbox"].values() if e["kind"] != "head_moved"]
    else:
        move = st["inbox"].get("head:" + observed)
        events = [move] if move else []
    if not events:
        return None
    return {"outcome": "action_needed", "events": sorted(events, key=lambda e: e["key"]),
            "fix_rounds_left": MAX_ROUNDS - st["fix_rounds_used"],
            "seconds_left": int(st["deadline_at"] - time.time())}


def cmd_wait(a):
    global _budget_end
    end = time.time() + min(a.max_wait, MAX_WAIT_S)
    _budget_end = time.time() + MAX_WAIT_S
    try:
        return wait_loop(a, end)
    except OutOfTime:
        emit({"outcome": "continue", "next_poll_in_s": 0})
        return 0
    finally:
        _budget_end = None


def wait_loop(a, end):
    immediate = a.immediate
    while True:
        now = time.time()
        with locked(a.pr, _budget_end) as (box, save):
            st = require(box, a.pr)
            if st["status"] != "running":
                if st.get("status_dirty"):
                    publish(st, save)
                out = {"outcome": st["status"], "handoff": st.get("pending_handoff")}
                if st["status"] == "stopped":
                    out["summary"] = stop_summary(st)
                emit(out)
                return 0
            ensure_worker_marker(st)
            require_worker_checkout(st)
            st["heartbeat_at"] = now
            if now >= st["deadline_at"]:
                # The cap stops the run even with a full inbox: the pending events ride
                # the stop summary, and no worker write runs past the cap.
                summary = finish(st, "two-hour cap reached", save)
                out = {"outcome": "stopped", "summary": summary}
                emit(out)
                return 0
            due = st["next_poll_at"]
            queued = inbox_result(st)
            refresh = immediate or (due <= now and (queued is not None or now < end))
            if refresh:
                # If a refresh fails, a retry must not deliver the old snapshot.
                st["next_poll_at"] = 0
            save(st)
            if queued and not refresh:
                emit(queued)
                return 0
            deadline = st["deadline_at"]
            run_id = st["run_id"]
        if refresh:
            immediate = False
            res = poll_once(a.pr, run_id, budget_end=_budget_end)
            if res:
                emit(res)
                return 0
            continue
        if now >= end:
            emit({"outcome": "continue", "next_poll_in_s": int(due - now)})
            return 0
        # Bounded by the slice, the next poll and the run deadline: a deadline that
        # arrives mid-sleep must end the run, not be slept through.
        sleep(max(1, min(due, end, deadline) - now))


def ack_keys(st, keys):
    """Move inbox events to surfaced; the event bodies stay in acked for the stop summary."""
    for key in keys or []:
        ev = st["inbox"].pop(key, None)
        if ev is None and key not in st["surfaced"]:
            raise Refused("no event %s in the inbox" % key)
        if ev is not None:
            st["acked"][key] = ev
        if key not in st["surfaced"]:
            st["surfaced"].append(key)


def review_projection(st, pr):
    """Recompute review work without advancing the polling cursor or consuming work."""
    return policy.review_work(st, review_snapshot(st["pr"]), make_trusted(st, pr["user"]["id"]))


def projection_versioned(key):
    """A projection-versioned review key ends in the 64-hex version review_event binds.
    Legacy keys from earlier driver iterations carry no comparable version."""
    suffix = key.rsplit(":", 1)[-1]
    return len(suffix) == 64 and all(c in "0123456789abcdef" for c in suffix.lower())


def current_pr(st):
    """The live PR, refused when it closed or moved off the watched head: review work
    delivered for the watched head is no longer current on either."""
    pr = gh_api("repos/%s/pulls/%d" % (REPO, st["pr"]))
    if pr["state"] != "open" or pr["head"]["sha"] != st["expected_head"]:
        raise Refused("PR closed or moved; review work is no longer current")
    return pr


def validate_review_acks(st, keys, target=None):
    """A reply or handoff must not act on a version that changed since delivery."""
    selected = {}
    for key in keys or []:
        event = st["inbox"].get(key) or st["acked"].get(key)
        if event is None:
            raise Refused("no event %s in the inbox" % key)
        if event["kind"] in REVIEW_EVENTS:
            selected.setdefault(event["source"], set()).add(key)
    if target is not None and selected and set(selected) != {target}:
        raise Refused("the acknowledgment does not match the reply target")
    if not selected:
        return
    versions = review_projection(st, current_pr(st))[4]
    # One key per source, and it must be the current version: a stale key must not
    # ride along under the cover of a current one.
    stale = {source for source, seen in selected.items()
             if len(seen) != 1 or versions.get(source) not in seen}
    if stale:
        raise Refused("review work changed; refresh with wait --immediate before acting")


def cmd_ack(a):
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        require_worker_checkout(st)
        ack_keys(st, a.keys)
        save(st)
    emit({"result": "acked", "keys": a.keys})
    return 0


def comments(pr, kind):
    path = "pulls/%d/comments" if kind == "inline" else "issues/%d/comments"
    return gh_api("repos/%s/%s?per_page=100" % (REPO, path % pr), jq=".[]", paginate=True)


def reply_tag(kind, to):
    # The tag carries the resource type: GitHub namespaces review, issue-comment and
    # inline ids separately, and a bare numeric tag would let a review reply and an
    # issue-comment reply to the same number shadow each other's recovery.
    return "<!-- babysit-pr reply-to:%s:%d -->" % (kind, to)


def legacy_tag(to):
    # Bare tags already on GitHub from this PR's own earlier driver iterations: they
    # cannot say which resource they answered and match any kind, so a rerun never
    # posts a duplicate reply under the operator's account.
    return "<!-- babysit-pr reply-to:%d -->" % to


def already_replied(c, to, kind, self_id):
    if not policy.is_own(c, self_id):
        return False
    if kind == "inline":
        return c.get("in_reply_to_id") == to
    # The correlation tag counts only in the machine footer immediately before the
    # signature: a tag quoted in a comment body is not a reply to that target.
    lines = (c.get("body") or "").rstrip().splitlines()
    return len(lines) >= 2 and lines[-2].strip() in (reply_tag(kind, to), legacy_tag(to)) \
        and lines[-1].strip() == policy.SIGNATURE


def post_reply(st, to, kind, body, existing=None, before_send=None):
    """Post one signed reply unless GitHub already holds the babysitter's reply to `to`
    (a crash between the post and the state save); records `to` in replied either way.
    existing is the PR's comments of that kind, fetched when None. The posted id or None.
    Replied entries carry the ORIGINATING resource type ("inline:"/"issue:"/"review:"):
    GitHub uses separate id spaces, and reviews are answered through issue comments, so
    the transport alone would alias a review id with a same-numbered issue comment."""
    key = kind + ":" + str(to)
    if key in policy.replied_keys(st):
        return None
    if existing is None:
        existing = comments(st["pr"], "inline" if kind == "inline" else "issue")
    if any(already_replied(c, to, kind, st["self_id"]) for c in existing):
        st["replied"].append(key)
        return None
    body = body.rstrip() + "\n\n" + policy.SIGNATURE
    if before_send is not None:
        before_send()
    if kind == "inline":
        res = gh_api("repos/%s/pulls/%d/comments/%d/replies" % (REPO, st["pr"], to), "POST", {"body": body})
    else:
        body = body[:-len(policy.SIGNATURE)] + reply_tag(kind, to) + "\n" + policy.SIGNATURE
        res = gh_api("repos/%s/issues/%d/comments" % (REPO, st["pr"]), "POST", {"body": body})
    st["replied"].append(key)
    return res["id"]


def cmd_reply(a):
    with open(a.body_file) as f:
        body = f.read()
    if "{commit}" in body:
        raise Refused("a reply naming {commit} must be queued in a fix handoff, "
                      "never posted before the push")
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        # A decision reply is posted by the session after the worker exited; a running
        # run is the worker's own recovery path. Staging and Bits stay running-only.
        kinds = ("running", "waiting_parent")
        require_active(st, kinds=kinds)
        # The trust gate does not stop at --ack: a bare reply must still target
        # something the projection delivered as an event (or the worker acked into a
        # staged handoff). Otherwise a steered worker could publish under the
        # operator's account in a stranger's thread.
        source = {"issue": "comment", "inline": "thread", "review": "review"}[a.kind]
        target = "%s:%d" % (source, a.to)
        if not any((ev or {}).get("source") == target
                   for ev in list(st["inbox"].values()) + list(st["acked"].values())):
            raise Refused("reply target %s was never delivered as an event; answer the "
                          "event the trust gate returned instead" % target)
        # The review-shaped target's delivered event pins a version: it validates the
        # bare reply against the live projection and is consumed with the reply.
        target_event = next((e for e in list(st["inbox"].values()) + list(st["acked"].values())
                             if (e or {}).get("source") == target and e.get("kind") in REVIEW_EVENTS),
                            None)

        def before_send():
            if a.ack:
                validate_review_acks(st, a.ack, target)
            elif target_event is not None:
                # A deferred decision may omit --ack, but a projection-versioned key
                # (64-hex suffix) must still project with the same version: a mismatch
                # means the text changed, and None means the source is gone or
                # untrusted — never merely edited. Legacy keys from earlier driver
                # iterations have no comparable version; presence stays their only
                # check. The PR itself must still be open at the watched head, as for
                # an explicit acknowledgment: a closed or moved PR can still project
                # the same version.
                pr = current_pr(st)
                current = review_projection(st, pr)[4].get(target)
                if projection_versioned(target_event["key"]) and current != target_event["key"]:
                    raise Refused("review work changed; refresh with wait --immediate before acting")
            require_active(st, kinds=kinds)

        posted = post_reply(st, a.to, a.kind, body, before_send=before_send)
        ack_keys(st, a.ack or ([target_event["key"]] if target_event else []))
        log(st, "answered", "%s %d" % (a.kind, a.to))
        publish(st, save)
    emit({"result": "posted" if posted else "already_replied", "id": posted})
    return 0


def cmd_trigger_bits(a):
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        require_active(st)
        pr = gh_api("repos/%s/pulls/%d" % (REPO, a.pr))
        require_active(st)
        require_worker_checkout(st)
        if pr["state"] != "open":
            raise Refused("PR is no longer open")
        head = pr["head"]["sha"]
        if a.head != head or head != st["expected_head"]:
            # The refuted findings belong to the event's head; re-requesting the current
            # head would spend a slot no review has considered yet.
            emit({"result": "head_moved", "event_head": a.head, "current": head})
            return 0
        if head in st["bits_rerequested"]:
            key = "bits:" + head
            if key in st["inbox"]:
                ack_keys(st, [key])  # consume the event the retry just handled
                save(st)
            emit({"result": "already_requested", "head": head})
            return 0
        key = "bits:" + head
        if (st["inbox"].get(key) or {}).get("kind") != "bits_red":
            raise Refused("no pending failed Bits review to re-request for this head")
        events, _, _, _, _ = review_projection(st, pr)
        if events:
            raise Refused("handle the queued review findings before re-requesting Bits")
        statuses = gh_api("repos/%s/commits/%s/status?per_page=100" % (REPO, head), jq=".statuses[]", paginate=True)
        if pr["base"]["ref"] != policy.BITS_BASE:
            raise Refused("Bits reviews only %s PRs; this PR targets %s"
                          % (policy.BITS_BASE, pr["base"]["ref"]))
        if policy.bits_state(statuses) != "failure":
            raise Refused("Bits is not failing on this head")
        require_active(st)
        # The statuses read and the checks above take API calls: re-read the PR so the
        # request cannot fire for a head the PR abandoned between the two reads.
        pr_now = gh_api("repos/%s/pulls/%d" % (REPO, a.pr))
        # The re-read lands after the cap check above: recheck immediately before the
        # write it protects, or a slow read pushes the POST past the run's deadline.
        if time.time() >= st["deadline_at"]:
            raise Refused("the run's two-hour cap is reached; no review requested")
        if pr_now["state"] != "open" or pr_now["head"]["sha"] != head:
            emit({"result": "head_moved", "event_head": head, "current": pr_now["head"]["sha"]})
            return 0
        gh_api("repos/%s/issues/%d/comments" % (REPO, a.pr), "POST", {"body": policy.BITS_TRIGGER})
        st["bits_rerequested"].append(head)
        ack_keys(st, [key])
        log(st, "Bits", "re-review requested on `%s` (%s)" % (head[:9], a.reason))
        publish(st, save)
    emit({"result": "requested", "head": head})
    return 0


def load_replies(path):
    if not path:
        return []
    with open(path) as f:
        replies = json.load(f)
    if not isinstance(replies, list) or not all(
            isinstance(r, dict) and isinstance(r.get("to"), int)
            and r.get("kind") in ("inline", "issue", "review")
            and isinstance(r.get("event"), str) and r["event"]
            and isinstance(r.get("body"), str) for r in replies):
        raise Refused('replies file must be a list of {"to": <id>, "kind": "inline"|"issue"|"review", '
                      '"event": "<the delivered event key the reply answers>", "body": "..."}')
    return replies


def parse_raw_delta(raw):
    """Parse one `git diff --raw --no-renames -z` capture into (files, bad_modes,
    typechanges). Raw -z records are ":<src mode> <dst mode> <src sha> <dst sha>
    <status>\0<path>\0"; modes and status come straight from Git, so mode flips,
    symlinks, gitlinks (embedded repository pointers) and type changes are visible
    without parsing prose like --summary, and the check is delta-scoped by
    construction. Used by staging (index vs base) and by apply (base vs the staged
    tree) so both sides enforce the identical guard."""
    records = raw.split(b"\0")
    files, bad_modes, typechanges = [], [], []
    for meta, path in zip(records[0::2], records[1::2]):
        if not meta:
            continue
        p = nul_paths(path + b"\0")[0]
        files.append(p)
        fields = meta.split()
        src_mode, dst_mode, status = fields[0][1:], fields[1], fields[4]
        if b"T" in status:
            typechanges.append(p)
        elif status == b"A" and dst_mode != b"100644":
            # Only plain-file creations: an executable, symlink or gitlink entry
            # cannot ride in as a new file, so a moved executable cannot dodge
            # the guard as a rename pair (--no-renames keeps the delta split).
            bad_modes.append(p)
        elif status == b"M" and (dst_mode != src_mode
                                 or dst_mode not in (b"100644", b"100755")):
            # A content-only change to a tracked executable is fine; a mode flip
            # or a retargeted symlink/gitlink is not.
            bad_modes.append(p)
    return sorted(files), sorted(bad_modes), sorted(typechanges)


def refuse_tree_delta(base, tree, scope, cwd):
    """The guard over one tree-to-tree delta, applied wherever the delta matters:
    staging (worker) and apply-handoff (session). Apply re-derives this from the Git
    objects themselves because the handoff state is worker-writable — a tree the
    worker staged behind the driver's back must fail here, not get signed."""
    rc, raw, err = run(["git", "diff", "--ignore-submodules=none", "--raw", "--no-renames",
                        "-z", base, tree], GIT_TIMEOUT_S, binary=True, cwd=cwd)
    if rc != 0:
        raise Refused("git diff failed: %s" % err.decode("utf-8", "replace").strip())
    files, bad_modes, typechanges = parse_raw_delta(raw)
    if not files:
        raise Refused("no changes to hand off")
    if typechanges:
        raise Refused("staged changes replace file types: " + ", ".join(typechanges[:5]))
    if bad_modes:
        raise Refused("staged changes alter file modes or add non-regular files: "
                      + ", ".join(bad_modes[:5]))
    check_files(files, scope)
    return files


def stage_tree(st, top, scope):
    """Collect the validated changes from a temporary index, never the worker's, and
    return (files, tree). The handoff contract is the tree OID: apply-handoff commits
    exactly this tree, so no patch bytes are captured or compared and no diff view
    (renames, prefixes, quoting, CWD scoping) can disagree about what changed."""
    with tempfile.TemporaryDirectory(dir=state_dir(), prefix=".idx-") as index_dir:
        env_index = dict(os.environ, GIT_INDEX_FILE=os.path.join(index_dir, "index"))

        def index_git(*args, binary=False):
            rc, out, err = run(["git", *args], GIT_TIMEOUT_S, cwd=top, env=env_index, binary=binary)
            if rc != 0:
                detail = err.decode("utf-8", "replace") if binary else err
                raise Refused("git %s failed: %s" % (args[0], detail.strip()))
            return out

        # Seed the index so ignored tracked files stay in the handoff. Enumerate
        # ignored untracked sources separately: tests can compile them without Git.
        index_git("read-tree", st["expected_head"])
        ignored = index_git("ls-files", "--others", "--ignored", "--exclude-standard", "-z", "--", *source_dirs())
        skipped = [p for p in ignored.split("\0") if p]
        if skipped:
            raise Refused("source files ignored by Git are missing from the handoff: " + ", ".join(skipped[:5]))
        index_git("add", "-A")
        # --ignore-submodules=none overrides a diff.ignoreSubmodules config that would
        # otherwise hide a staged gitlink from this capture and let it escape the
        # scope and mode checks the tree still carries.
        raw = index_git("diff", "--ignore-submodules=none", "--cached", "--raw", "--no-renames",
                        "-z", st["expected_head"], binary=True)
        files, bad_modes, typechanges = parse_raw_delta(raw)
        if not files:
            raise Refused("no changes to hand off")
        if typechanges:
            raise Refused("staged changes replace file types: " + ", ".join(typechanges[:5]))
        if bad_modes:
            raise Refused("staged changes alter file modes or add non-regular files: "
                          + ", ".join(bad_modes[:5]))
        files = sorted(files)
        check_files(files, scope)
        skipped = [p for p in scope if p not in files and os.path.exists(os.path.join(top, p))
                   and git("ls-files", "--error-unmatch", p, check=False, cwd=top) is None]
        if skipped:
            raise Refused("declared files are not staged: " + ", ".join(skipped))
        return files, index_git("write-tree").strip()


def target_digest(st, kind, to):
    """sha256 of the reply target's current body, or None when it is gone. Reviews,
    issue comments and inline threads use separate id spaces and endpoints."""
    paths = {"inline": "repos/%s/pulls/comments/%d", "issue": "repos/%s/issues/comments/%d",
             "review": "repos/%s/pulls/%d/reviews/%d"}
    path = paths[kind]
    args = (REPO, st["pr"], to) if kind == "review" else (REPO, to)
    c = gh_api(path % args, ok404=True)
    if c is None or c.get("body") is None:
        return None
    if kind == "review":
        # A dismissal reuses the body: a body-only digest would answer a thread that
        # no longer blocks. The author id rides along so a re-posted review by a
        # different account cannot inherit the old digest.
        payload = json.dumps({"body": c.get("body"), "state": c.get("state"),
                              "user": (c.get("user") or {}).get("id")}, sort_keys=True)
    else:
        payload = c["body"]
    return hashlib.sha256(payload.encode("utf-8", "surrogatepass")).hexdigest()


def cmd_stage_handoff(a):
    with open(a.summary_file) as f:
        summary = f.read()
    if not summary.strip():
        raise Refused("a handoff needs a non-empty summary")
    replies = load_replies(a.replies_file)
    for r in replies:
        # Pin the version the drafted reply answers, outside the state lock: a reviewer
        # who edits or deletes the finding before the push lands must not receive an
        # answer to stale text. The reply loop re-checks the digest at post time.
        d = target_digest({"pr": a.pr}, r["kind"], r["to"])
        if d is None:
            raise Refused("reply target %s %d no longer exists" % (r["kind"], r["to"]))
        r["target_digest"] = d
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        require_active(st)
        reply_versions = []
        for r in replies:
            # A queued reply publishes under the operator's signature, so it must
            # answer an event the projection actually delivered — the same gate the
            # direct cmd_reply applies. The digest check above only proves existence.
            # The reply names the exact delivered event (its versioned key), not just
            # the source: a reviewer edit between drafting and staging would otherwise
            # be absorbed into the digest pinned above, and the reply drafted for the
            # original text would publish against the edited one.
            src = {"issue": "comment", "inline": "thread", "review": "review"}[r["kind"]]
            target = "%s:%d" % (src, r["to"])
            ev = st["inbox"].get(r["event"]) or st["acked"].get(r["event"])
            if ev is None:
                if not any((e or {}).get("source") == target
                           for e in list(st["inbox"].values()) + list(st["acked"].values())):
                    raise Refused("queued reply target %s %d was never delivered as an event"
                                  % (r["kind"], r["to"]))
                raise Refused("queued reply event %s was never delivered; name the key the "
                              "trust gate returned" % r["event"])
            if ev.get("source") != target:
                raise Refused("queued reply event %s does not answer %s %d"
                              % (r["event"], r["kind"], r["to"]))
            if ev.get("kind") in REVIEW_EVENTS and projection_versioned(r["event"]):
                reply_versions.append(r["event"])
        if st.get("pending_handoff"):
            raise Refused("run is %s; a handoff is staged only from a running run" % st["status"])
        if a.kind in ("fix", "rebase") and (st["fix_rounds_used"] >= MAX_ROUNDS or time.time() >= st["deadline_at"]):
            # Refuse before any staging: a fix or rebase this run can never push
            # (ensure_landed charges a round and guard_push enforces the same caps
            # for both kinds), and the session's rebase work is expensive.
            raise Refused("this run cannot push another %s (%d of %d rounds used, cap %s); "
                          "the session pushes the %s itself or starts a new run"
                          % (a.kind, st["fix_rounds_used"], MAX_ROUNDS,
                             "passed" if time.time() >= st["deadline_at"] else "pending",
                             a.kind))
        blockers = {}
        for r in gh_api("repos/%s/pulls/%d/reviews?per_page=100" % (REPO, a.pr),
                        jq=".[]", paginate=True):
            if r.get("user") and r.get("state") in ("APPROVED", "CHANGES_REQUESTED", "DISMISSED"):
                blockers[r["user"]["login"]] = r["state"]
        # COMMENTED and PENDING do not replace an earlier approval or change request.
        blockers = {login for login, state in blockers.items() if state == "CHANGES_REQUESTED"}
        strangers = [r for r in a.reviewers or [] if r not in blockers]
        if strangers:
            raise Refused("--reviewers may name only authors of CHANGES_REQUESTED reviews on this PR: %s"
                          % ", ".join(strangers))
        handoff = {"kind": a.kind, "summary": summary, "replies": replies, "posted": [], "dead": [],
                   "reviewers": a.reviewers or [], "reviewers_done": [], "acks": a.ack or [],
                   "phase": "staged", "base_head": st["expected_head"]}
        if a.kind == "fix":
            if not a.message_file or not a.scope:
                raise Refused("a fix handoff needs --message-file and --scope")
            top = git("rev-parse", "--show-toplevel")
            if top == st["parent_checkout"]:
                # The parent checkout is the session's own worktree: staging here would
                # sweep the session's edits into the worker's fix and rewrite its index.
                raise Refused("staging must run from the worker worktree, never the "
                              "session checkout %s" % st["parent_checkout"])
            if git("rev-parse", "HEAD") != st["expected_head"]:
                raise Refused("worker HEAD is not the PR head %s; stage uncommitted edits "
                              "on top of it, never a commit" % st["expected_head"][:9])
            files, tree = stage_tree(st, top, a.scope)
            with open(a.message_file) as f:
                handoff.update(message=f.read(), files=files, scope=a.scope, tree=tree)
        # Each queued reply's delivered version must still be the current one, checked
        # after the digest was pinned: an edit before this point fails here, an edit
        # after it fails the post-time digest check. The acks ride the same check.
        validate_review_acks(st, handoff["acks"] + reply_versions)
        require_active(st)
        ack_keys(st, handoff["acks"])
        if handoff["kind"] == "fix":
            # Pin the tree with a ref only once staging is accepted: write-tree objects
            # are unreferenced, and a gc prune older than gc.pruneExpire would erase
            # the handoff before the session applies it. The pin commit carries its
            # own identity (a checkout without user.name would fail commit-tree) and
            # is never pushed.
            pin = git("-c", "user.name=babysit-pr", "-c", "user.email=babysit-pr@invalid",
                      "-c", "commit.gpgsign=false", "commit-tree", handoff["tree"], "-m",
                      "babysit-pr handoff pin (PR %d)" % a.pr, cwd=top)
            git("update-ref", handoff_pin_ref(a.pr), pin, cwd=top)
        st["status"], st["pending_handoff"] = "waiting_parent", handoff
        st["heartbeat_at"] = 0  # the worker exits now; a later start must resume, not see it live
        log(st, "handoff", "%s for the session: %s" % (a.kind, summary.strip().splitlines()[0][:120]))
        publish(st, save)
    emit({"result": "staged", "kind": a.kind, "files": handoff.get("files")})
    return 0


def handoff_pin_ref(pr):
    return "refs/babysit-pr/pr-%d-handoff" % pr


def drop_handoff_pin(pr):
    git("update-ref", "-d", handoff_pin_ref(pr), check=False)


def push_pending(st):
    return (st.get("pending_handoff") or {}).get("phase") in ("pushing", "pushed")


def pending(st, kinds, allow_parked=False):
    h = st.get("pending_handoff")
    ready = st["status"] == "waiting_parent" or (allow_parked and st["status"] == "stopped" and push_pending(st))
    if not ready or not h or h["kind"] not in kinds:
        raise Refused("no pending %s handoff" % "/".join(kinds))
    return h


def cmd_apply_handoff(a):
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        h = pending(st, ("fix",))
        if h["phase"] == "pushing":
            raise Refused("a push attempt is pending; reconcile it with push-and-reply")
        if h["phase"] != "staged":
            if h["phase"] == "committed":
                emit({"result": "already_applied", "commit": h["commit"],
                      "review_range": "%s..%s" % (h["base_head"], h["commit"])})
                return 0
            emit({"result": "already_applied", "commit": h["commit"]})
            return 0
        if current_branch_ref() != "refs/heads/" + st["branch"]:
            raise Refused("check out %s in the session checkout first" % st["branch"])
        # Path-limited Git commands (apply, worktree diffs, reset) only touch paths
        # under the CWD: run them from the repository root or a valid handoff would
        # silently stage nothing when the session's shell sits in a subdirectory.
        root = git("rev-parse", "--show-toplevel")
        # A handoff staged by an older driver, or a tree a gc pruned despite the pin,
        # cannot be applied; refuse with the fix instead of crashing on a KeyError.
        if not h.get("tree") or git("cat-file", "-t", h["tree"], check=False, cwd=root) != "tree":
            raise Refused("the staged handoff tree is missing from the repository; re-stage the fix")
        # The handoff state is worker-writable: re-derive every guard from the Git
        # objects themselves. A tree the worker staged behind the driver's back (a
        # symlink to ~/.ssh, a 100755 script on an allowlisted path) fails here instead
        # of being materialized and signed by the session.
        refuse_tree_delta(h["base_head"], h["tree"], h["scope"], root)
        operation_paths = ("MERGE_HEAD", "CHERRY_PICK_HEAD", "REVERT_HEAD", "sequencer", "rebase-merge", "rebase-apply")
        if any(os.path.exists(git("rev-parse", "--git-path", path)) for path in operation_paths):
            # A paused operation can have a clean index. Do not let the handoff's
            # commit complete the operator's operation instead.
            raise Refused("a merge or sequencer operation is in progress; abort or conclude "
                          "it before applying the handoff")
        # Repo-wide on purpose: untracked files elsewhere in the checkout would be
        # overwritten by read-tree or ride along in local builds.
        untracked = git("ls-files", "--others", "--exclude-standard", cwd=root).splitlines()
        if untracked:
            raise Refused("session checkout has untracked, non-ignored files that would ride "
                          "along in local builds while staying out of the commit: %s"
                          % ", ".join(untracked[:5]))
        # read-tree --reset -u materializes the tree wholesale and would silently
        # overwrite a local file git ignores at any path the handoff adds or rewrites.
        for p in nul_paths(run(["git", "diff", "--ignore-submodules=none", "--raw", "--no-renames",
                                "--diff-filter=AM", "-z", h["base_head"], h["tree"]],
                               GIT_TIMEOUT_S, binary=True, cwd=root)[1])[1::2]:
            if os.path.lexists(os.path.join(root, p)) \
                    and git("check-ignore", "-q", p, check=False, cwd=root) is not None:
                raise Refused("the handoff overwrites a locally ignored file: %s; move or "
                              "remove it first" % p)
        head = git("rev-parse", "HEAD")
        resume = False
        if head == h["base_head"] and h.get("applying"):
            if not git("status", "--porcelain", "--untracked-files=no"):
                # The intent flag was saved but the apply never ran: a clean tree means a
                # fresh apply, not a refusal loop.
                h.pop("applying", None)
                save(st)
            else:
                # A crash between `git read-tree --reset -u` and the commit leaves the
                # handoff state in the index and worktree. Resume only when the whole
                # tracked worktree, captured into a temporary index over the base,
                # yields exactly the staged tree; an operator edit anywhere makes it
                # differ and falls back to the dirty-tree refusal below. A failed or
                # timed-out capture proves nothing, and its git error is reported.
                try:
                    with tempfile.TemporaryDirectory(dir=state_dir(), prefix=".res-") as rd:
                        renv = dict(os.environ, GIT_INDEX_FILE=os.path.join(rd, "index"))
                        for step in (["read-tree", h["base_head"]], ["add", "-A"]):
                            rc, _, err = run(["git"] + step, GIT_TIMEOUT_S, cwd=root, env=renv)
                            if rc != 0:
                                raise Refused("resume probe failed at git %s: %s"
                                              % (step[0], err.strip()))
                        rc, out, err = run(["git", "write-tree"], GIT_TIMEOUT_S, cwd=root, env=renv)
                        if rc != 0:
                            raise Refused("resume probe failed at git write-tree: %s" % err.strip())
                        tree = out.strip()
                except (EnvError, ValueError):
                    # Refused is deliberately not an EnvError: a probe failure raised
                    # above reaches the operator with its git error. Only timeouts and
                    # unexpected failures prove nothing.
                    tree = None
                resume = tree == h["tree"]
                if not resume:
                    raise Refused("a previous apply left the checkout dirty with something other "
                                  "than this handoff; commit or stash those changes first")
        elif git("status", "--porcelain", "--untracked-files=no"):
            raise Refused("session checkout has uncommitted changes; commit or stash them first")
        if head != h["base_head"]:
            # A crash after the commit but before the save leaves HEAD one signed, single-
            # parent commit past the base carrying exactly the handoff tree: adopt it.
            parents = git("rev-list", "--parents", "-n", "1", head).split()[1:]
            if parents == [h["base_head"]] and is_signed(head) \
                    and git("rev-parse", "%s^{tree}" % head, cwd=root) == h["tree"]:
                h["phase"], h["commit"] = "committed", head
                h.pop("applying", None)
                drop_handoff_pin(a.pr)
                save(st)
                emit({"result": "adopted", "commit": head, "review_range": "%s..%s" % (h["base_head"], head)})
                return 0
            raise Refused("session HEAD is not the handoff base %s" % h["base_head"][:9])
        if not resume:
            h["applying"] = True  # intent saved before the index changes: the retry path
            save(st)              # above recognizes the applied state after a crash
        # The whole index becomes the staged tree; untracked files were refused
        # above, so nothing unrelated is overwritten, and -u materializes both
        # new content and removals in the worktree. Idempotent on the resume path:
        # it rematerializes any file a mid-checkout crash skipped.
        git("read-tree", "--reset", "-u", h["tree"], cwd=root)
        try:
            h["commit"] = commit_handoff(h, root)
        except (Refused, EnvError):
            # Restore the base tree so the next apply-handoff starts clean. This
            # discards the applied handoff and any edit made inside the read-tree
            # to rollback window: the two adjacent commands below, normally
            # sub-second on the session's own checkout.
            git("reset", "-q", "--hard", h["base_head"], cwd=root)
            h.pop("applying", None)
            save(st)
            raise
        h.pop("applying", None)
        h["phase"] = "committed"
        drop_handoff_pin(a.pr)
        save(st)
    emit({"result": "committed", "commit": h["commit"], "review_range": "%s..%s" % (h["base_head"], h["commit"])})
    return 0


def nul_paths(raw):
    """Decode a NUL-separated -z path list. Text mode would translate carriage returns
    and replace undecodable bytes, collapsing distinct names; surrogates survive the
    state file and match on both sides of every comparison."""
    return [p.decode("utf-8", "surrogateescape") for p in raw.split(b"\0") if p]


def committed_files(base, commit, cwd=None):
    # -z keeps paths raw: line output quotes non-ASCII names and would never match
    # the handoff's stored file list. --name-only carries no diff prefixes.
    return sorted(nul_paths(run(["git", "diff", "--ignore-submodules=none", "--name-only",
                                 "--no-renames", "-z", base, commit],
                                GIT_TIMEOUT_S, binary=True, cwd=cwd)[1]))


def is_signed(commit):
    """True when the commit's signature verifies against a trusted key (%G? is G). A
    gpgsig header alone proves nothing; SSH signatures verify only against
    gpg.ssh.allowedSignersFile."""
    return git("log", "-1", "--no-show-signature", "--format=%G?", commit, check=False) == "G"


def commit_handoff(h, cwd=None):
    """Commit the staged handoff tree with the checkout's signing config; the new SHA.
    Refuses (with HEAD possibly one commit past the base) on a file mismatch, a failed
    commit, or an unsigned result; a timed-out commit raises EnvError."""
    files = sorted(nul_paths(run(["git", "diff", "--cached", "--name-only", "--no-renames", "-z",
                                  "HEAD"], GIT_TIMEOUT_S, binary=True, cwd=cwd)[1]))
    if files != sorted(h["files"]):
        raise Refused("applied files %s differ from the staged list" % files)
    check_files(files, h["scope"])
    with tempfile.NamedTemporaryFile("w", delete=False, dir=state_dir(), prefix=".msg-") as f:
        f.write(h["message"])
    try:
        rc, _, err = run(["git", "commit", "-q", "-F", f.name], GIT_TIMEOUT_S)
    finally:
        os.unlink(f.name)
    if rc != 0:
        raise Refused("git commit failed: %s" % err.strip())
    commit = git("rev-parse", "HEAD")
    if not is_signed(commit):
        raise Refused("the commit is unsigned or its signature does not verify (set commit.gpgsign "
                      "and, for SSH keys, gpg.ssh.allowedSignersFile); never push unsigned commits")
    # A pre-commit hook that formats and stages extra files would change the tree the
    # worker staged: the commit must carry exactly the handoff's tree, byte for byte.
    if git("rev-parse", "%s^{tree}" % commit, cwd=cwd) != h["tree"]:
        raise Refused("the committed tree differs from the staged handoff tree; not pushed")
    return commit


def review_marker_fresh(st, branch, commit):
    src = trusted_source("utils/review-marker.py", fetch_trusted_rev(st))
    remote, base = fetch_branch(st, st["base"])  # the --base range reads this tracking ref
    # The base is pinned explicitly: without --base, review-marker.py picks the base
    # recorded in the marker itself, so a marker written against a different range
    # (stacked or retargeted PR) would pass this guard.
    rc, out, err = run(["python3", "-I", "-", "check", "--branch", branch, "--commit", commit,
                        "--base", "%s/%s" % (remote, st["base"])],
                       GIT_TIMEOUT_S, stdin=src)
    return rc == 0, (err or out).strip(), base


def guard_push(st, h, head, base):
    """Refuse a push past the round cap or the run deadline, a push whose outgoing commits
    are unsigned, or a rebase handoff whose HEAD is not a linear replay of the base as
    fetched now (a merge of the base into the old branch must never pass as a rebase)."""
    if st["fix_rounds_used"] >= MAX_ROUNDS:
        raise Refused("fix-push round cap (%d) reached" % MAX_ROUNDS)
    if time.time() >= st["deadline_at"]:
        raise Refused("the run's two-hour cap has passed; start a new run to push")
    outgoing = "%s..%s" % (h["base_head"], head)
    if h["kind"] == "rebase":
        # Use the same freshly fetched base the review marker check used.
        if head == base:
            # An empty replay can erase the whole PR. Only the operator may
            # decide to publish one outside the handoff push path.
            raise Refused("the rebase candidate is the upstream base itself; no replay to push")
        if run(["git", "merge-base", "--is-ancestor", base, head], GIT_TIMEOUT_S)[0] != 0:
            raise Refused("HEAD is not rebased onto %s/%s; rebase first" % (st["remote"], st["base"]))
        if git("rev-list", "--min-parents=2", "%s..%s" % (base, head)):
            # A merge of the fetched base into the old branch reaches the base through
            # its second parent and would satisfy the ancestor check above; a rebase of
            # any number of commits carries no merge commit in the replayed range.
            raise Refused("HEAD contains a merge commit above %s/%s; rebase instead"
                          % (st["remote"], st["base"]))
        # A rebase pushes only the replay above the fetched base; the base's own new
        # commits are already upstream and their signatures are not this push's to vouch.
        outgoing = "%s..%s" % (base, head)
    # The signature requirement covers the commits actually pushed, not only the one
    # apply-handoff made: an unsigned amendment or replay must not slip through.
    commits = git("rev-list", "--no-merges", outgoing).split()
    unsigned = [c for c in commits if not is_signed(c)]
    if unsigned:
        raise Refused("outgoing commits are unsigned or unverified: %s"
                      % ", ".join(c[:9] for c in unsigned))


def push_tip(st):
    # Probe the push URL, not the fetch URL. Only the repository the lease targets
    # can supply evidence that the candidate landed.
    dest = push_destination(st)
    if not st.get("head_repo") or not remote_hosts_repo(dest, st["head_repo"]):
        raise Refused("remote %s does not identify the PR's head repository %s"
                      % (st["remote"], st.get("head_repo")))
    ref = "refs/heads/" + st["branch"]
    rows = git("ls-remote", "--refs", dest, ref, timeout=GH_TIMEOUT_S)
    # The pattern also matches ref-name tails. Only the exact ref proves which
    # commit is on the PR branch, even if Git returns a lookalike first.
    for row in rows.splitlines():
        sha, _, remote_ref = row.partition("\t")
        if remote_ref == ref:
            return dest, sha
    return dest, ""


def merge_contains(pr, candidate):
    if not (candidate and pr.get("merged") and pr.get("merge_commit_sha")):
        return False
    # compare/candidate...merge describes the merge relative to the candidate.
    # Only ahead/identical proves the merged history contains that commit.
    cmp = gh_api("repos/%s/compare/%s...%s" % (REPO, candidate, pr["merge_commit_sha"]), ok404=True)
    return (cmp or {}).get("status") in ("ahead", "identical")


def is_ancestor(ancestor, descendant):
    rc, _, err = run(["git", "merge-base", "--is-ancestor", ancestor, descendant], GIT_TIMEOUT_S)
    if rc not in (0, 1):
        raise EnvError("cannot check commit ancestry: " + err.strip()[-300:])
    return rc == 0


def probe_landing(st, h, pr, candidate):
    """Return (confirmed, push URL, tip). A merge can prove landing without the
    head repository. An advanced tip must contain a candidate absent from the base."""
    error = None
    try:
        dest, tip = push_tip(st)
    except (EnvError, Refused) as e:
        error, dest, tip = e, None, None
    if candidate and tip == candidate:
        return True, dest, tip
    if candidate and (pr.get("merged") or (tip and tip != h["base_head"])) \
            and not is_ancestor(candidate, h["base_head"]):
        if merge_contains(pr, candidate):
            return True, dest, tip
        if tip:
            # Fetch the observed object, not the branch again: a concurrent write
            # may have changed the branch after ls-remote established the tip.
            if git("cat-file", "-e", tip + "^{commit}", check=False) is None:
                git("fetch", "-q", "--no-tags", "--no-write-fetch-head", dest, tip, timeout=PUSH_TIMEOUT_S)
            if is_ancestor(candidate, tip):
                return True, dest, tip
    if error is not None:
        raise error
    return False, dest, tip


def require_reviewed(st, candidate):
    fresh, why, base = review_marker_fresh(st, st["branch"], candidate)
    if not fresh:
        raise Refused("review marker not fresh for %s; run pre-pr-review first: %s" % (candidate[:9], why))
    return base


def prepare_candidate(st, h):
    if current_branch_ref() != "refs/heads/" + st["branch"]:
        raise Refused("check out %s in the session checkout first" % st["branch"])
    root = git("rev-parse", "--show-toplevel")
    head = git("rev-parse", "HEAD")
    if h["phase"] == "pushing" and head != h["candidate"]:
        raise Refused("push intent is for %s, not the current checkout; no new candidate may replace it"
                      % h["candidate"][:9])
    if head == h["base_head"]:
        raise Refused("HEAD is still the handoff base: nothing to push (not rebased?)")
    if h["kind"] == "fix" and head != h["commit"]:
        # An amendment or one appended commit may refine a reviewed fix, but must
        # preserve its declared file set and parentage to use the handoff's lease.
        parents = git("rev-list", "--parents", "-n", "1", head).split()[1:]
        if parents not in ([h["base_head"]], [h["commit"]]) or not is_signed(head) \
                or committed_files(h["base_head"], head, cwd=root) != sorted(h["files"]):
            raise Refused("HEAD is neither the handoff commit %s nor a signed, file-set-preserving "
                          "amendment or append to it on the handoff base; re-stage the fix" % h["commit"][:9])
    base = require_reviewed(st, head)
    guard_push(st, h, head, base)
    return head, base


def landing_recorded(st, h):
    # Older closed-PR recoveries could save reply progress without accounting for
    # the push. Do not resume replies on the strength of the phase alone.
    return h.get("phase") == "pushed" and h["base_head"] != h["pushed"] == st["expected_head"] \
        and st["pushed"][-1:] == [h["pushed"]]


def saved_candidate(h):
    if h["phase"] == "pushing":
        return h["candidate"]
    # A legacy incomplete receipt is recoverable only against the stored fix commit,
    # not a rebase SHA inferred by the old driver from the checkout.
    if h["phase"] == "pushed" and h.get("commit") != h["pushed"]:
        return None
    return h.get("commit")


def require_push_target(st, h, pr):
    """Require a new send to still match the watched PR and the lease base."""
    if pr["state"] != "open":
        raise Refused("PR is no longer open; no push attempted")
    target = pr.get("base") or {}
    source = pr.get("head") or {}
    if (target.get("ref"), source.get("ref")) != (st["base"], st["branch"]) \
            or ((target.get("repo") or {}).get("full_name") or "").lower() != st["base_repo"].lower() \
            or ((source.get("repo") or {}).get("full_name") or "").lower() != st["head_repo"].lower():
        raise Refused("PR base or head target changed since start; no push attempted")
    if source.get("sha") != h["base_head"]:
        # A moved base is not a clobber risk: the marker and ancestry checks bind the
        # replay to the freshly fetched base. A moved head would rewrite pushed work.
        raise Refused("PR head moved from the handoff base; no push attempted")


def ensure_landed(st, h, save):
    """Persist the exact push intent before Git, and the landing with its accounting
    before any reply. A process restart sees one side of each atomic state replacement."""
    if landing_recorded(st, h):
        return
    ready = "committed" if h["kind"] == "fix" else "staged"
    if h["phase"] not in (ready, "pushing", "pushed"):
        raise Refused("handoff phase %s cannot be pushed; run apply-handoff first" % h["phase"])
    path = "repos/%s/pulls/%d" % (REPO, st["pr"])
    pr = gh_api(path)
    # A staged rebase has no known candidate. Guessing from the local checkout
    # can credit a rebase nobody performed.
    candidate = saved_candidate(h)
    landed, dest, tip = probe_landing(st, h, pr, candidate)
    if not landed and h["phase"] == ready:
        # The versions the handoff acknowledges were current at staging. A reviewer
        # may have edited or withdrawn one since; a new push must not publish replies
        # that answer text nobody can read anymore. A resumed `pushing` intent has
        # already passed this gate and only retries its saved candidate, and a
        # confirmed landing needs no new send, so the check runs only here — after
        # the landing probe, whose confirmed push has already moved the head.
        validate_review_acks(st, h.get("acks"))
    if landed:
        if h["phase"] == "committed" and pr["state"] == "open":
            require_reviewed(st, candidate)
    else:
        if st["status"] == "stopped" or h["phase"] == "pushed" or pr["state"] != "open":
            raise Refused("landing cannot be confirmed; handoff retained, no reply posted")
        require_push_target(st, h, pr)
        if tip != h["base_head"]:
            raise Refused("push refused: remote tip is not the lease base or a confirmed candidate; handoff retained")
        candidate, base = prepare_candidate(st, h)
        prior_phase = h["phase"]
        if prior_phase != "pushing":
            h["phase"], h["candidate"] = "pushing", candidate
            save(st)
        try:
            if time.time() >= st["deadline_at"]:
                raise Refused("the run's two-hour cap has passed; no push attempted")
            # Git leases the branch tip, not the PR state. Narrow the window by reading
            # the target after preparation; the Git update is not atomic with this read.
            require_push_target(st, h, gh_api(path))
            if time.time() >= st["deadline_at"]:
                raise Refused("the run's two-hour cap has passed; no push attempted")
        except (Refused, EnvError):
            # This invocation has not sent a push. Only an intent saved by an
            # earlier invocation can still be uncertain.
            if prior_phase != "pushing":
                h["phase"] = prior_phase
                del h["candidate"]
                save(st)
            raise
        ref = "refs/heads/" + st["branch"]
        # The lease covers one branch, not tags. Pin the source as well: HEAD may
        # move after the review check or after an interrupted attempt.
        rc, _, err = run(["git", "push", "--no-follow-tags", dest, "--force-with-lease=%s:%s" % (ref, h["base_head"]),
                          "%s:%s" % (candidate, ref)], PUSH_TIMEOUT_S)
        if rc != 0:
            raise Refused("push not confirmed; retry push-and-reply to reconcile: " + err.strip()[-500:])

    old = st["expected_head"]
    if old != candidate and old not in st.setdefault("previous_heads", []):
        st["previous_heads"].append(old)
        del st["previous_heads"][:-8]
    h["phase"], h["pushed"] = "pushed", candidate
    # Record what this handoff landed, not a maintainer's later commit. The next
    # poll must still surface that head move for an explicit adoption decision.
    st["expected_head"] = candidate
    st["fix_rounds_used"] += 1
    st["pushed"].append(candidate)
    log(st, "pushed", "`%s` — %s" % (candidate[:9], h["summary"].strip().splitlines()[0][:100]))
    save(st)


def cmd_push_and_reply(a):
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        h = pending(st, ("fix", "rebase"), allow_parked=True)
        ensure_landed(st, h, save)
        short = h["pushed"][:9]
        # Keyed kind:id like replied: an inline comment and a review can share a number.
        settled = set(h["posted"]) | {d.get("key") for d in h.get("dead", [])}
        todo = [r for r in h["replies"] if handoff_reply_key(r) not in settled]
        existing = {k: comments(a.pr, k) for k in {r["kind"] for r in todo}}
        for r in todo:
            # The idempotency check precedes the validity check: a reply already on
            # GitHub (posted before a crash that lost the save) is recorded as posted,
            # never re-judged against a target the reviewer may have edited since.
            if any(already_replied(c, r["to"], r["kind"], st["self_id"]) for c in existing[r["kind"]]):
                # Record the receipt in the run's replied set too: the handoff dies at
                # the end of this command, and a receipt only on it is lost with it,
                # reviving the answered comment as work in the next projection.
                if handoff_reply_key(r) not in policy.replied_keys(st):
                    st["replied"].append(handoff_reply_key(r))
                h["posted"].append(handoff_reply_key(r))
                save(st)
                continue
            if "target_digest" in r:
                # Re-check against the live target at post time: the landing resume must
                # not answer a finding the reviewer edited while the push ran.
                now_digest = target_digest(st, r["kind"], r["to"])
                if now_digest != r["target_digest"]:
                    reason = "reply target %s %d changed or was deleted since staging" % (r["kind"], r["to"])
                    h.setdefault("dead", []).append({"key": handoff_reply_key(r), "to": r["to"],
                                                     "kind": r["kind"], "reason": reason})
                    log(st, "reply-dead", "%s %d: changed since staging" % (r["kind"], r["to"]))
                    save(st)
                    continue
            try:
                post_reply(st, r["to"], r["kind"], r["body"].replace("{commit}", short), existing[r["kind"]])
            except EnvError as e:
                if isinstance(e, OutOfTime) or not _reply_gone(e):
                    raise  # transient: the next invocation retries it
                # A reply whose target is gone or rejected is never postable: dead-letter
                # it instead of stranding the remaining replies behind it forever.
                h.setdefault("dead", []).append({"key": handoff_reply_key(r), "to": r["to"],
                                                 "kind": r["kind"], "reason": str(e)[:200]})
                log(st, "reply-dead", "%s %d: %s" % (r["kind"], r["to"], str(e)[:80]))
                save(st)
                continue
            h["posted"].append(handoff_reply_key(r))
            save(st)
        done = h.setdefault("reviewers_done", [])
        remaining = [login for login in h["reviewers"] if login not in done]
        if remaining:
            requested = {u["login"] for u in (gh_api("repos/%s/pulls/%d/requested_reviewers" % (REPO, a.pr),
                                                     ok404=True) or {}).get("users", [])}
            for login in remaining:
                if login in requested:
                    done.append(login)  # an interrupted run already requested it
                    continue
                try:
                    gh_api("repos/%s/pulls/%d/requested_reviewers" % (REPO, a.pr), "POST",
                           {"reviewers": [login]})
                except EnvError as e:
                    attempts = h.setdefault("re_request_attempts", {})
                    # 400/404/410/422 are terminal (gone or invalid). A 429 is
                    # transient outright — the limit clears. A 403 is ambiguous — a
                    # non-collaborator is permanent, a secondary rate limit is not —
                    # and the two cannot be told apart by string: retry it, bounded,
                    # and record it as terminal once the bound is spent. Everything
                    # else (5xx, network, timeouts) stays transient.
                    transient = isinstance(e, OutOfTime) or "HTTP 429" in str(e) \
                        or ("HTTP 403" in str(e) and attempts.get(login, 0) < RE_REQUEST_RETRY_LIMIT) \
                        or not any(c in str(e) for c in
                                   ("HTTP 400", "HTTP 403", "HTTP 404", "HTTP 410", "HTTP 422"))
                    if transient:
                        attempts[login] = attempts.get(login, 0) + 1
                        if not isinstance(e, OutOfTime):
                            save(st)
                        raise  # the next invocation retries; the login stays pending
                    # Terminal (404/410/422, or a 403 that stayed rejected past the
                    # retry bound): record it so the retry never repeats the POST.
                    st["flags"].append("re-request of %s rejected: %s" % (login, e))
                done.append(login)
                save(st)
        st["pending_handoff"], st["heartbeat_at"] = None, 0
        st["replies_dead"] = st.get("replies_dead", []) + h.get("dead", [])
        if st["status"] == "waiting_parent":
            st["status"] = "running"
            st["next_poll_at"], st["idle_polls"] = 0, 0
        publish(st, save)
    emit({"result": "pushed", "commit": h["pushed"], "replies_posted": h["posted"],
          "replies_dead": h.get("dead", []),
          "fix_rounds_left": MAX_ROUNDS - st["fix_rounds_used"]})
    return 0


def handoff_reply_key(r):
    return "%s:%d" % (r["kind"], r["to"])


def _reply_gone(e):
    """A reply failure GitHub will repeat forever: the target thread is gone, or the
    body is rejected. Transient failures (5xx, 429, 403 secondary rate limits,
    budgets) must keep retrying."""
    return any(code in str(e) for code in ("HTTP 400", "HTTP 404", "HTTP 410", "HTTP 422"))


def discard_handoff(st, pr, restore_acks):
    """The single teardown for any path that drops pending_handoff: a discarded
    handoff's acknowledgments move back to the inbox (the queued work is being
    thrown away, not handled — a dropped fix must not report its findings as
    answered), the tree pin goes with it, and the applying intent clears. resolve,
    drop-push and start-after-abandonment all go through here."""
    h = st.get("pending_handoff") or {}
    if restore_acks:
        for key in h.get("acks") or []:
            ev = st["acked"].pop(key, None)
            if ev is not None:
                st["inbox"][key] = ev
            if key in st["surfaced"]:
                st["surfaced"].remove(key)
    st["pending_handoff"] = None
    st.pop("applying", None)
    drop_handoff_pin(pr)


def cmd_resolve_handoff(a):
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        h = st.get("pending_handoff") or {}
        if a.drop_push:
            # A confirmed rejection is recoverable, but only the branch itself can
            # prove it: the observed tip must be neither the lease base (a retry
            # can still land), nor the candidate, nor a descendant of it. A missing
            # or unreachable tip, a moved base or a probe error leave the intent
            # for push-and-reply, which may still reconcile it.
            if not push_pending(st):
                raise Refused("no push intent to drop")
            if landing_recorded(st, h) or h["phase"] != "pushing" or not h.get("candidate"):
                raise Refused("the push landed; finish it with push-and-reply")
            pr = gh_api("repos/%s/pulls/%d" % (REPO, a.pr))
            landed, _, tip = probe_landing(st, h, pr, h["candidate"])
            rejected = not landed and pr["state"] == "open" and tip \
                and tip != h["base_head"] and not is_ancestor(h["candidate"], tip)
            if landed:
                raise Refused("the push landed; finish it with push-and-reply")
            if not rejected:
                raise Refused("the push outcome is not a confirmed rejection; "
                              "reconcile with push-and-reply or stop --park-push")
            # The discarded fix's findings return to the inbox (see discard_handoff).
            discard_handoff(st, a.pr, restore_acks=True)
            st["status"], st["heartbeat_at"] = "running", 0
            st["next_poll_at"] = 0
            log(st, "asked", "push intent dropped after a confirmed rejection: %s" % a.note)
            publish(st, save)
            emit({"result": "resolved", "expected_head": st["expected_head"]})
            return 0
        if h.get("kind") not in ("decision", "rebase", "fix") or not (
                st["status"] == "waiting_parent"
                or (st["status"] == "stopped" and (push_pending(st) or h.get("phase") in ("staged", "committed")))):
            raise Refused("no pending decision/rebase/fix handoff")
        if landing_recorded(st, h):
            raise Refused("the fix is pushed; finish it with push-and-reply")
        if push_pending(st):
            # The subprocess or server can still complete after a negative probe.
            # Parking stops the run without deleting the only recovery record.
            raise Refused("push outcome not recorded; reconcile with push-and-reply or stop --park-push")
        # An explicit session decision may adopt the current PR head; otherwise
        # preserve the expected head and let the normal head-move flow decide.
        current = gh_api("repos/%s/pulls/%d" % (REPO, a.pr))["head"]["sha"]
        if current != st["expected_head"] and not a.adopt_head:
            raise Refused("the PR head moved to %s; resolving would silently adopt it. "
                          "Pass --adopt-head to watch the new head, or handle the "
                          "head_moved decision first" % current[:9])
        if a.adopt_head:
            # The adopted head joins previous_heads exactly like a session push:
            # a later return to it must be a re-surfaced move, not a lag replay
            # or a suppressed ack (A→B→A→B with external adoptions included).
            old = st["expected_head"]
            if old != current and old not in st.setdefault("previous_heads", []):
                st["previous_heads"].append(old)
                del st["previous_heads"][:-8]
            # adopted_heads persists past the lag-window clear of previous_heads: it is
            # what lets a later return to this head void the decision taken now, while
            # a move acked but not yet adopted stays the pending decision.
            if current not in st.setdefault("adopted_heads", []):
                st["adopted_heads"].append(current)
            st["expected_head"] = current
            # A snapshot read before the adoption must not commit after it and report
            # the superseded head as a fresh move.
            st["snapshot_at"] = time.time()
        # A discarded fix's findings return to the inbox (see discard_handoff); a
        # decided question or a dropped rebase keeps its acknowledgments — the
        # session already acted on them.
        discard_handoff(st, a.pr, restore_acks=h.get("kind") == "fix")
        st["status"], st["heartbeat_at"] = "running", 0
        st["next_poll_at"] = 0
        log(st, "asked", "%s resolved by the session" % h["kind"])
        publish(st, save)
    emit({"result": "resolved", "expected_head": st["expected_head"]})
    return 0


def publish(st, save):
    """Save, then update the status comment. A failed update never fails the command:
    status_dirty stays set, and the next poll, wait, stop or publishing command retries."""
    global _status_deferred
    st["status_dirty"] = True
    save(st)
    try:
        publish_status(st)
    except EnvError:  # includes a write the wait budget skipped
        _status_deferred = True
        return
    _status_deferred = False
    st["status_dirty"] = False
    save(st)


def finish(st, reason, save):
    """Flip the run to stopped and close the status comment. Idempotent; a repeat retries
    a status update that failed."""
    if st["status"] != "stopped":
        st["status"], st["stop_reason"], st["stopped_at"] = "stopped", reason, hhmm()
        log(st, "stopped", reason)
        publish(st, save)
    elif st.get("status_dirty"):
        publish(st, save)
    return stop_summary(st)


def stop_summary(st):
    return {k: st.get(k) for k in CARRIED + ("pushed", "flags", "untrusted", "stop_reason", "pending_handoff",
                                               "acked", "inbox", "replies_dead")}


def cmd_stop(a):
    with locked(a.pr) as (box, save):
        st = require(box, a.pr)
        h = st.get("pending_handoff") or {}
        if landing_recorded(st, h):
            raise Refused("the fix is pushed but its replies are not; run push-and-reply first")
        if push_pending(st) and st["status"] != "stopped" and not a.park_push:
            raise Refused("the push outcome is not recorded; reconcile with push-and-reply or stop --park-push")
        if h.get("phase") == "committed":
            raise Refused("the fix is committed but not pushed; run push-and-reply, or resolve-handoff "
                          "and drop the local commit first")
        summary = finish(st, a.reason, save)
    emit({"result": "stopped", "summary": summary})
    return 0


def cmd_status(a):
    with locked(a.pr) as (box, _):
        st = require(box, a.pr)
        # The session uses this ref for the rebase and pre-pr-review --base steps; the
        # push remote is the head repository's, not the trusted base repository's.
        try:
            st["base_remote"] = trusted_remote(st)[0]
        except EnvError:
            st["base_remote"] = None  # the trust gate reports its own failure elsewhere
        emit(st)
    return 0


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)

    def add(name, fn, help_text):
        p = sub.add_parser(name, help=help_text)
        p.add_argument("--pr", type=int, required=True)
        p.set_defaults(fn=fn)
        return p
    w = add("worktree", cmd_worktree, "create an isolated worker worktree at the PR head")
    w.add_argument("--dir", required=True, help="path for the new worktree (must not exist)")
    w.add_argument("--head", required=True, help="exact PR head the session approved for the worker")
    add("start", cmd_start, "open or resume the run (session checkout)")
    w = add("wait", cmd_wait, "poll until an event needs the worker, the run ends, or the slice elapses")
    w.add_argument("--max-wait", type=int, default=MAX_WAIT_S)
    w.add_argument("--immediate", action="store_true")
    k = add("ack", cmd_ack, "mark inbox events handled")
    k.add_argument("keys", nargs="+")
    r = add("reply", cmd_reply, "post one non-fix reply")
    r.add_argument("--to", type=int, required=True)
    r.add_argument("--kind", choices=("inline", "issue", "review"), required=True)
    r.add_argument("--body-file", required=True)
    r.add_argument("--ack", nargs="*")
    t = add("trigger-bits", cmd_trigger_bits, "request a fresh Bits review once per head")
    t.add_argument("--reason", required=True)
    t.add_argument("--head", required=True, help="the head whose bits_red event is handled; refused when "
                                  "the PR has moved on")
    s = add("stage-handoff", cmd_stage_handoff, "hand a fix, decision or rebase to the session")
    s.add_argument("--kind", choices=("fix", "decision", "rebase"), required=True)
    s.add_argument("--summary-file", required=True)
    s.add_argument("--message-file")
    s.add_argument("--replies-file")
    s.add_argument("--scope", nargs="*")
    s.add_argument("--reviewers", nargs="*")
    s.add_argument("--ack", nargs="*")
    add("apply-handoff", cmd_apply_handoff, "apply and commit a staged fix (session checkout)")
    add("push-and-reply", cmd_push_and_reply, "push, then post the queued replies (session checkout)")
    v = add("resolve-handoff", cmd_resolve_handoff, "drop a handoff the session settled otherwise")
    v.add_argument("--note", required=True)
    v.add_argument("--adopt-head", action="store_true",
                   help="watch the PR head GitHub has now; only for an explicit "
                        "head_moved decision")
    v.add_argument("--drop-push", action="store_true",
                   help="clear a push intent a fresh probe proves was never delivered; "
                        "only for a confirmed rejection")
    p = add("stop", cmd_stop, "stop the run")
    p.add_argument("--reason", required=True)
    p.add_argument("--park-push", action="store_true", help="stop without clearing an unconfirmed push")
    add("status", cmd_status, "print the run state")
    a = ap.parse_args(argv)
    try:
        return a.fn(a)
    except Refused as e:
        emit({"result": "refused", "reason": str(e)})
        return 1
    except (EnvError, OSError, ValueError) as e:
        emit({"result": "error", "reason": str(e)})
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
