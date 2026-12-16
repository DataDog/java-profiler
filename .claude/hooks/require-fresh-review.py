#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Claude Code PreToolUse hook: block `gh pr create|new|ready` while the branch's review
marker is stale. Create also checks the ticket reference and PR-writing conventions;
ready checks description freshness and whether the live description and labels satisfy
those conventions. `gh pr edit` skips the marker and freshness checks but checks the
conventions when changing the description or labels. A single plain create/new/ready
call that certainly targets another repository is not gated. Pushes are gated by
.githooks/pre-push."""

import base64
import json
import os
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timedelta, timezone
import re
import shlex
import subprocess
import sys

# Matched on raw text, not parsed: subshells, `bash -c`, if/then and multi-line
# commands cannot hide it. The cost is a false block when the text is only quoted.
PR_CMD = re.compile(r"\bgh\b[^\n]*?\bpr\s+(create|new|ready|edit)\b([^\n;&|)]*)")
# Anything that can point gh or git at another checkout than the payload cwd.
DIR_CHANGE = re.compile(r"(^|[\s;&|(){}'\"])(cd|pushd|popd)([\s;&|(){}'\"]|$)"
                        r"|\bGIT_(DIR|WORK_TREE)=|\benv\b[^\n;&|]*\s(-C|--chdir)\b", re.M)
# Only a single direct gh PR command can treat every quoted argument as data.
SIMPLE_PR = re.compile(r"gh[ \t]+(?:(?:-R[ \t]*|--repo(?:=|[ \t]+))[^ \t]+[ \t]+)?"
                       r"pr[ \t]+(?:create|new|ready|edit)(?=[ \t]|$)")
# The hook runs before the command, so a git step that moves HEAD in the same command
# would be judged on the pre-command state.
GIT_STATE_CHANGE = re.compile(r"\bgit\b[^\n;&|]*?\s(commit|switch|checkout|rebase|reset|"
                              r"merge|cherry-pick|am|pull|revert|stash|restore)\b")
# A redirection whose target runs a command substitution executes it while the gated
# gh command runs. The operator must be at a word boundary and the target word
# immediately after it must contain the substitution -- a ">" inside quoted title
# text does not pair with a "$(" in a later argument. Single-quoted targets are
# literal in bash and never run substitutions.
REDIRECTION_SUBST = re.compile(
    r"(?:^|[\s;&|()])"
    r"[0-9]*(?<!\\\\)[<>]{1,2}&?[ \t]*"
    r"[^ \t;&|()\n`]*"
    r"(\$(?=\()|`)"
)
# What an exempted command must spell its target as: no host aliases or other forms.
OWNER_REPO = re.compile(r"[\w.-]+/[\w.-]+")
PR_URL = re.compile(r"https://github\.com/([\w.-]+/[\w.-]+)/pull/\d+/?")
# A committer date further ahead than this is a broken clock, not a push from the future:
# the description gate fails open because no description edit can ever postdate it.
COMMIT_DATE_SKEW = timedelta(minutes=5)
# Every character an exempted command may contain. Anything else (\r, \, expansions, operators)
# might split differently in bash than in shell_words, so it keeps the command gated.
PLAIN_COMMAND = re.compile(r"[A-Za-z0-9 ._:/=@'\",+-]+")
# The repository this gate protects, whatever the checkout's remotes point at.
PROTECTED_REPO = "datadog/java-profiler"
REMOTE_URL = re.compile(r"(?:https://|ssh://git@|git@)github\.com[:/]([\w.-]+/[\w.-]+?)(?:\.git)?/?")
# git_out and the canonical policy-commit loader are copied in require-fresh-review.py,
# require-gradle-wrapper.py, protect-knowledgebase.py, .githooks/pre-push, and
# utils/review-marker.py (babysit-pr.py copies git_out only); change all copies together.
CANONICAL_URL = re.compile(
    r"(?:https://github\.com/|ssh://git@github\.com/|git@github\.com:)"
    r"datadog/java-profiler(?:\.git)?/?",
    re.I | re.A,
)
SANDBOX_PROXY_GITHUB = re.compile(
    r"https://code-gen-sandbox\.datadog\.com/github\.com/datadog/java-profiler(?:\.git)?/?",
    re.I | re.A,
)
SANDBOX_PROXY_GITHTTP = re.compile(
    r"https://code-gen-sandbox\.datadog\.com/githttp/[0-9]+/([A-Za-z0-9_-]+)/?",
    re.I | re.A,
)
POLICY_REF = "refs/ddprof-policy/main"
POLICY_FETCH = "git fetch https://github.com/DataDog/java-profiler.git main:" + POLICY_REF
HEAD_FLAG = re.compile(r"(^|\s)(--head\b|-H)")
BASE_FLAG = re.compile(r"(?:^|\s)(?:--base[= ]\s*|-B\s*)(['\"]?)([^\s'\"]+)\1")


def git_out(args, cwd):
    res = subprocess.run(["git", *args], cwd=cwd, stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL)
    return res.stdout.decode(errors="replace").strip() if res.returncode == 0 else None


def exact_commit(ref, cwd):
    """Commit OID for exact full `ref` (never resolves tags/short names), or None."""
    oid = git_out(["show-ref", "--verify", "--hash", ref], cwd)
    return git_out(["rev-parse", "--verify", "--quiet", oid + "^{commit}"], cwd) if oid else None


def canonical_sandbox_githttp(url):
    """True when `url` is a Bits Code /githttp/<org>/<base64url(repoID)> route for this repo."""
    m = SANDBOX_PROXY_GITHTTP.fullmatch(url)
    if not m:
        return False
    seg = m.group(1)
    try:
        raw = base64.urlsafe_b64decode(seg + "=" * (-len(seg) % 4))
    except ValueError:
        return False
    return (base64.urlsafe_b64encode(raw).decode("ascii").rstrip("=") == seg
            and raw.isascii()
            and raw.decode("ascii").lower() == "github.com/datadog/java-profiler")


def canonical_remote(name, cwd):
    """True when every fetch URL of `name` (after insteadOf) is canonical DataDog/java-profiler,
    or its Bits Code sandbox Git proxy when SANDBOX_IDENTITY is set."""
    urls = [u for u in (git_out(["remote", "get-url", "--all", name], cwd) or "").splitlines() if u]
    if not urls:
        return False
    in_sandbox = bool(os.environ.get("SANDBOX_IDENTITY"))
    for u in urls:
        if CANONICAL_URL.fullmatch(u):
            continue
        if in_sandbox and (SANDBOX_PROXY_GITHUB.fullmatch(u) or canonical_sandbox_githttp(u)):
            continue
        return False
    return True


def trusted_policy_commit(cwd):
    """(commit_oid, fetch_hint) for executable policy.
    Prefers exact POLICY_REF over canonical remote main so an explicit recovery fetch wins."""
    remotes = (git_out(["remote"], cwd) or "").split()
    ordered = (["origin"] if "origin" in remotes else []) + sorted(r for r in remotes if r != "origin")
    canonical = [r for r in ordered if canonical_remote(r, cwd)]
    hint = ("git fetch %s main:refs/remotes/%s/main" % (canonical[0], canonical[0])
            if canonical else POLICY_FETCH)
    oid = exact_commit(POLICY_REF, cwd)
    if oid:
        return oid, hint
    for remote in canonical:
        oid = exact_commit("refs/remotes/%s/main" % remote, cwd)
        if oid:
            return oid, hint
    return None, hint


def _lex_shell(text):
    """[(kind, start, end)] over `text` per bash's token rules. Kinds:
    "comment" (# at a word boundary to end of line), "redir" (redirection operator
    with optional fd digits -- the target word is NOT included), "sub" ($( ) or
    backtick command substitution -- the body is opaque, nested quotes are skipped),
    "op" (; & | parentheses and newlines -- command boundaries), "data" (quoted
    spans, including the delimiters, and bare words). Substitutions inside double
    quotes are emitted separately from their literal parts, because bash expands
    them there; single-quoted text never contains them. Unterminated constructs are
    emitted as data for the rest of the line, failing toward data."""
    spans = []
    word_start = True
    i, n = 0, len(text)
    while i < n:
        ch = text[i]
        if ch == "\\" and i + 1 < n:
            # an escaped character (\>, \<, ...) is data, never an operator
            i += 2
            word_start = False
            continue
        if ch == "#" and word_start:
            end = text.find("\n", i)
            end = n if end == -1 else end
            spans.append(("comment", i, end))
            i = end
            word_start = True
            continue
        if ch in "<>":
            start = i
            if word_start:
                while start > 0 and text[start - 1].isdigit():
                    start -= 1
            j = i
            while j < n and text[j] in "<>&":
                j += 1
            op_text = text[start:j]
            if op_text != "<<" and text[j:j + 1] != "(":
                spans.append(("redir", start, j))
                i = j
                word_start = True
                continue
            spans.append(("op", start, j))
            i = j
            word_start = False
            continue
        if ch in ";&|()":
            j = i + 1
            while j < n and text[j] == ch and ch in ";&":
                j += 1
            spans.append(("op", i, j))
            i = j
            word_start = True
            continue
        if ch == "\n":
            spans.append(("op", i, i + 1))
            i += 1
            word_start = True
            continue
        if ch == "'":
            j = i + 1
            while j < n and text[j] != "'":
                j += 1
            end = min(j + 1, n)
            spans.append(("data", i, end))
            i = end
            word_start = False
            continue
        if ch == "$" and text[i + 1:i + 2] == "'":
            j = i + 2
            while j < n and text[j] != "'":
                if text[j] == "\\":
                    j += 1
                j += 1
            end = min(j + 1, n)
            spans.append(("data", i, end))
            i = end
            word_start = False
            continue
        if ch == '"' or (ch == "$" and text[i + 1:i + 2] == '"'):
            start = i
            j = i + (2 if ch == "$" else 1)
            while j < n and text[j] != '"':
                if text[j] == "\\":
                    j += 2
                    continue
                if text[j] == "$" and text[j + 1:j + 2] == "(":
                    if j > start:
                        spans.append(("data", start, j))
                    sub_start = j
                    depth = 1
                    j += 2
                    while j < n and depth:
                        c = text[j]
                        if c in "'\"":
                            q = c
                            j += 1
                            while j < n and text[j] != q:
                                if q == '"' and text[j] == "\\":
                                    j += 1
                                j += 1
                        elif c == "(":
                            depth += 1
                        elif c == ")":
                            depth -= 1
                        j += 1
                    spans.append(("sub", sub_start, min(j, n)))
                    start = min(j, n)
                    j -= 1
                    continue
                if text[j] == "`":
                    if j > start:
                        spans.append(("data", start, j))
                    k = j + 1
                    while k < n and text[k] != "`":
                        if text[k] == "\\":
                            k += 1
                        k += 1
                    spans.append(("sub", j, min(k + 1, n)))
                    start = min(k + 1, n)
                    j = start
                    continue
                j += 1
            end = min(j + 1, n)
            spans.append(("data", start, end))
            i = end
            word_start = False
            continue
        if ch == "$" and text[i + 1:i + 2] == "(":
            sub_start = i
            depth = 1
            j = i + 2
            while j < n and depth:
                c = text[j]
                if c in "'\"":
                    q = c
                    j += 1
                    while j < n and text[j] != q:
                        if q == '"' and text[j] == "\\":
                            j += 1
                        j += 1
                elif c == "(":
                    depth += 1
                elif c == ")":
                    depth -= 1
                j += 1
            spans.append(("sub", sub_start, min(j, n)))
            i = min(j, n)
            word_start = False
            continue
        if ch == "`":
            j = i + 1
            while j < n and text[j] != "`":
                if text[j] == "\\":
                    j += 1
                j += 1
            spans.append(("sub", i, min(j + 1, n)))
            i = min(j + 1, n)
            word_start = False
            continue
        if ch == "\\" and i + 1 < n:
            spans.append(("data", i, i + 2))
            i += 2
            word_start = False
            continue
        word_start = ch in " \t"
        i += 1
    return spans


def _strip_shell_noise(text):
    """Blank, at their original positions, shell constructs that carry no gh argument:
    an unquoted comment tail (`#` at a word boundary to end of line), an unquoted
    redirection with its target (never code, whatever it expands to), and everything
    after the first unquoted command operator (`;`, `&`, `|`, parentheses). Quoted
    spans are untouched, so quoted values -- including ones starting with `#` or
    shell punctuation -- survive shlex as data."""
    out = list(text)
    operators = ";&|()<>\n"
    word_start = True
    i, n = 0, len(text)
    while i < n:
        ch = text[i]
        pair = text[i:i + 2]
        if ch == "\\":
            i += 2
            word_start = False
            continue
        if ch in "'\"":
            quote = ch
            j = i + 1
            while j < n and text[j] != quote:
                if quote == '"' and text[j] == "\\":
                    j += 1
                j += 1
            i = j + 1
            word_start = False
            continue
        if ch == "$" and pair in ("$'", '$"'):
            j = i + 2
            while j < n and text[j] != "'":
                if text[j] == "\\":
                    j += 1
                j += 1
            i = j + 1
            word_start = False
            continue
        redir_fd = r"[0-9]*[<>]{1,2}&?" if word_start else r"[<>]{1,2}&?"
        m_redir = re.match(redir_fd + r"[ \t]*", text[i:])
        if m_redir and not m_redir.group(0).startswith("<<"):
            j = i + m_redir.end()
            while j < n and text[j] in " \t":
                j += 1
            if j < n and text[j] in "'\"":
                q = text[j]
                k = j + 1
                while k < n and text[k] != q:
                    k += 1
                end = (k + 1) if k < n else n
                if q == '"' and ("$(" in text[j:end] or "`" in text[j:end]):
                    end = j  # a substitution target is code: keep it visible
                else:
                    # an adjacent suffix ("build log".txt) belongs to the same word
                    while end < n and text[end] not in " \t;&|()<>`'\"":
                        end += 1
                out[i:end] = " " * (end - i)
                i = max(end, j)
                word_start = True
                continue
            m_target = re.match(r"[^\s;&|()<>`]*", text[j:])
            end = j + m_target.end()
            # a target starting a command substitution is code: blank only the
            # operator and let the substitution reach the guard's scan (the class
            # stops at '(' , so a bare "$" followed by "(" is the tell)
            if (m_target.group(0) == "$" and text[j + 1:j + 2] == "(") \
                    or "`" in text[j:end]:
                end = j
            out[i:end] = " " * (end - i)
            i = max(end, j)
            word_start = True
            continue
        if ch == "#" and word_start:
            end = text.find("\n", i)
            end = n if end == -1 else end
            out[i:end] = " " * (end - i)
            i = end
            word_start = True
            continue
        if ch in operators:
            out[i:] = " " * (n - i)
            break
        word_start = ch in " \t"
        i += 1
    return "".join(out)


def strip_quoted_literals(command):
    """Remove top-level comments and mask quoted data only in a plain gh PR call.
    Other commands may interpret a quoted argument as code (e.g. bash -c or eval).
    If shell syntax makes quote/comment boundaries uncertain, use the raw input."""
    out, masked = [], []
    word_start, simple = True, True
    operators = ";&|()<>"
    i, n = 0, len(command)
    while i < n:
        ch = command[i]
        pair = command[i:i + 2]
        if ch == "#" and word_start:
            end = command.find("\n", i)
            i = end if end != -1 else n
            continue
        if ch == "`" or pair in ("$(", "${", "$[", '$"', "<<", "<(", ">(", "((", "[["):
            return command
        redir_fd = r"[0-9]*[<>]{1,2}&?" if word_start else r"[<>]{1,2}&?"
        m_redir = re.match(redir_fd + r"[ \t]*", command[i:])
        if m_redir and not m_redir.group(0).startswith("<<"):
            # An unquoted redirection is never code: its operator and a plain target
            # are data for the gates, so both tracks blank the whole construct. An
            # empty target (`foo >` at end of line) is not recognizable: raw input.
            j = i + m_redir.end()
            while j < n and command[j] in " \t":
                j += 1
            if j < n and command[j] in "'\"":
                # a quoted target is a file path: consume the span as data too --
                # but bash evaluates $( ) and backticks inside double quotes, so a
                # target carrying substitutions is code and stays visible
                q = command[j]
                k = j + 1
                while k < n and command[k] != q:
                    k += 1
                if k >= n:
                    return command
                if q == '"' and ("$(" in command[j:k] or "`" in command[j:k]):
                    return command
                end = k + 1
                while end < n and command[end] not in " \t;&|()<>`'\"":
                    end += 1
                blank = " " * (end - i)
                out.append(blank)
                masked.append(blank)
                word_start = True
                i = end
                continue
            m_target = re.match(r"[^\s;&|()<>`'\"]*", command[j:])
            if (not m_target.group(0) or (m_target.group(0) == "$"
                    and command[j + 1:j + 2] == "(")
                    or "`" in command[j:j + m_target.end()]):
                return command
            end = j + m_target.end()
            blank = " " * (end - i)
            out.append(blank)
            masked.append(blank)
            word_start = True
            i = end
            continue
        if ch == "\\":
            if len(pair) == 1:
                return command
            if pair == "\\\n":
                # Joining a split token may form new syntax, such as a heredoc operator.
                if not word_start or (i and command[i - 1] in operators):
                    return command
            else:
                word_start = False
                out.append(pair)
                masked.append(pair)
            i += 2
            continue
        ansi = pair == "$'"
        if ansi or ch in "'\"":
            quote = "'" if ansi else ch
            j = i + (2 if ansi else 1)
            while j < n and command[j] != quote:
                if (quote == '"' or ansi) and command[j] == "\\":
                    if quote == '"' and command[j + 1:j + 2] == "\n":
                        return command  # May join an expansion opener across two lines.
                    j += 2
                    continue
                if quote == '"' and (command[j] == "`" or command[j:j + 2] in ("$(", "${", "$[")):
                    return command
                j += 1
            if j >= n:
                return command
            out.append(command[i:j + 1])
            masked.append("_literal_")  # Keep the word boundary, including for adjacent spans.
            i = j + 1
            word_start = False
            continue
        operator = ch in operators
        simple = simple and not operator
        word_start = operator or ch in " \t\n"
        out.append(ch)
        masked.append(ch)
        i += 1
    text = "".join(masked)
    candidate = text.strip(" \t\n")
    return text if simple and "\n" not in candidate and SIMPLE_PR.match(candidate) else "".join(out)


def _is_plain_gh(text):
    return bool(SIMPLE_PR.match(text))


def redirect_substitution(text):
    """True when a redirection's target runs a command substitution: the target
    executes while the gated gh command runs. For plain gh calls a lexer-based
    walk identifies the actual redirect operators (no false positives on ">" in
    quoted titles); for compound commands a conservative raw-text scan catches
    the pattern even inside quoted wrappers like bash -c."""
    if not _is_plain_gh(text):
        return bool(re.search(r"[<>][ \t]*[^;\n]*?\$\(", text))
    spans = _lex_shell(text)
    in_target = False
    for kind, s, e in spans:
        if kind == "redir":
            in_target = True
        elif kind == "sub":
            if in_target:
                return True
        elif kind == "op":
            in_target = False
    return False


def words(text):
    try:
        return shlex.split(text)
    except ValueError:
        return text.split()


def gh_query(args, cwd):
    """stdout of a gh query, or None when gh, network or auth fails."""
    try:
        res = subprocess.run(["gh", *args], cwd=cwd, stdout=subprocess.PIPE,
                             stderr=subprocess.DEVNULL, timeout=10)
    except (OSError, subprocess.TimeoutExpired):
        return None
    out = res.stdout.decode().strip()
    return out if res.returncode == 0 and out else None


def origin(name):
    return name if name.startswith("origin/") else "origin/" + name


def ready_target(args, repo, cwd):
    """(PR number, node id, head oid, check arguments) for the PR the PR-ready subcommand
    targets, from GitHub so the commits the PR holds are checked; ("", "", "", []) means
    the current branch, None that it cannot be resolved."""
    selector = pr_selector(args)
    out = gh_query(["pr", "view", *selector[:1], *(["-R", repo] if repo else []), "--json",
                    "id,number,headRefName,headRefOid,baseRefName", "-q",
                    '"\\(.id) \\(.number) \\(.headRefName) \\(.headRefOid) \\(.baseRefName)"'], cwd)
    if not out or len(out.split()) != 5:
        return None if selector else ("", "", "", [])
    pr_id, number, head, oid, base = out.split()
    return number, pr_id, oid, ["--branch", head, "--commit", oid, "--base", origin(base)]


# `gh pr create` flags that take a value, plus the global -R; short form -> long form.
VALUE_FLAGS = {"-t": "--title", "-b": "--body", "-F": "--body-file", "-B": "--base",
               "-H": "--head", "-r": "--reviewer", "-a": "--assignee", "-l": "--label",
               "-p": "--project", "-m": "--milestone", "-T": "--template", "-R": "--repo",
               "--recover": "--recover"}
FILL_FLAGS = ("-f", "--fill", "--fill-first", "--fill-verbose")
# The only valueless tokens the text is judged with. Anything else (--web, --editor,
# --dry-run in any spelling, a combined short flag, a stray word) makes the text unknown.
JUDGED_FLAGS = FILL_FLAGS + ("-d", "--draft")
# `gh pr edit` flags with a value; only --body/--body-file and --add-label/--remove-label
# can move the description or labels the conventions check judges, and only --repo can
# retarget the edit, so only edits carrying one of those are gated or exempted.
EDIT_VALUE_FLAGS = {"--add-assignee", "--add-label", "--add-project", "--add-reviewer",
                    "--remove-assignee", "--remove-label", "--remove-project",
                    "--remove-reviewer", "--attach", "--title", "--body", "--body-file",
                    "--milestone", "--base", "--repo"}
EDIT_SHORT = {"-b": "--body", "-F": "--body-file", "-t": "--title", "-B": "--base",
              "-m": "--milestone", "-R": "--repo"}


def parse_flags(tokens):
    """({long flag: [values]}, {other flags}) in pflag syntax (`--x v`, `--x=v`, `-x v`,
    `-xv`); a value is never read as a flag. None when a value flag has no value."""
    values, others, i = {}, set(), 0
    while i < len(tokens) and tokens[i] != "--":
        t = tokens[i]
        long = None
        if t.startswith("--"):
            name, attached, value = t.partition("=")
            if name in VALUE_FLAGS.values():
                long = name
        elif t[:2] in VALUE_FLAGS:
            long = VALUE_FLAGS[t[:2]]
            # pflag accepts -f=value; the equals sign is a separator, not value text.
            value = t[2:]
            if value.startswith("=") and len(value) > 1:
                value = value[1:]
            attached = value
        if long is None:
            others.add(t)
        else:
            if not attached:
                i += 1
                if i == len(tokens):
                    return None
                value = tokens[i]
            values.setdefault(long, []).append(value)
        i += 1
    return values, others


def last(values):
    return values[-1] if values else None


def autofill(cwd, base, mode):
    """(title, body) that gh's `mode` fill flag derives from the commits since `base`: one
    commit or --fill-first gives the first commit's subject and body; several give the
    branch name with `-`/`_` as spaces and the subjects, plus bodies for --fill-verbose."""
    # gh lists `log --cherry base...head`: no merges, patch-equivalent commits kept.
    log = git_out(["log", "--reverse", "--right-only", "--no-merges", "--format=%s%x00%b%x01",
                   "refs/remotes/%s...HEAD" % base], cwd)
    commits = [c.lstrip("\n").split("\0", 1) for c in (log or "").split("\1") if c.strip()]
    if not commits:
        return None
    if len(commits) == 1 or mode == "--fill-first":
        return commits[0][0], commits[0][1]
    branch = git_out(["symbolic-ref", "--quiet", "--short", "HEAD"], cwd)
    if branch is None:
        return None
    verbose = mode == "--fill-verbose"
    return re.sub("[-_]", " ", branch), "\n".join(s + ("\n" + b if verbose else "")
                                                  for s, b in commits)


SHELL_PUNCTUATION = "();<>|&\n"


def shell_words(text):
    """`text` split into shell words, with punctuation tokenized separately when
    unquoted; None when the quoting does not parse."""
    try:
        lexer = shlex.shlex(text, posix=True, punctuation_chars=SHELL_PUNCTUATION)
        lexer.whitespace = " \t\r"
        lexer.commenters = ""
        lexer.whitespace_split = True
        return list(lexer)
    except ValueError:
        return None


def first_command_args(tokens):
    """Keep arguments before a shell operator, redirection, newline or comment.

    Callers run _strip_shell_noise first, so unquoted comments and redirections are
    already blank and a token that looks like shell punctuation can only be quoted
    data: an empty quoted argument is a value, not an operator.
    """
    for i, t in enumerate(tokens):
        if t and set(t).issubset(SHELL_PUNCTUATION):
            return tokens[:i]
    return tokens


def foreign_target(command, top):
    """OWNER/REPO, lowercase, of another repository that `command` (as typed) certainly
    targets: one plain `gh [-R R] pr create|new|ready` call whose target and remotes are
    spelled strictly (utils/README.md). None whenever that is not certain."""
    if not PLAIN_COMMAND.fullmatch(command):
        return None
    tokens = shell_words(command)
    # PLAIN_COMMAND already rules out operators, redirections and comments.
    if not tokens or tokens[0] != "gh" or "--" in tokens or "" in tokens or \
            any(re.match(r"-[^-]{2}", t) for t in tokens):
        return None
    values, positional, i = {}, [], 1
    while i < len(tokens):
        t = tokens[i]
        name, eq, value = t.partition("=")
        if not t.startswith("-"):
            positional.append(t)
        elif eq and name in VALUE_FLAGS.values():
            values.setdefault(name, []).append(value)
        elif (t in VALUE_FLAGS or t in VALUE_FLAGS.values()) and i + 1 < len(tokens):
            i += 1
            values.setdefault(VALUE_FLAGS.get(t, t), []).append(tokens[i])
        elif t not in JUDGED_FLAGS:
            return None  # a flag this list lacks might take the next word as its value
        i += 1
    if positional[:1] != ["pr"] or len(positional) < 2 or \
            positional[1] not in ("create", "new", "ready"):
        return None
    selectors = positional[2:]
    if positional[1] == "ready" and selectors and "/" in selectors[0]:
        url = PR_URL.fullmatch(selectors[0]) if len(selectors) == 1 else None
        target = url.group(1) if url else None  # gh takes a PR URL's repository over -R
    else:
        repos = values.get("--repo", [])
        target = repos[0] if len(repos) == 1 and OWNER_REPO.fullmatch(repos[0]) else None
    if target is None:
        return None
    # Every fetch and push URL git uses, after url.<base>.insteadOf/pushInsteadOf.
    remotes = [REMOTE_URL.fullmatch(u) for u in remote_urls(top)]
    if not remotes or not all(remotes):
        return None
    names = {m.group(1).lower() for m in remotes} | {PROTECTED_REPO}
    target = target.lower()
    if target in names or target.split("/")[1] in {n.split("/")[1] for n in names}:
        return None
    # A fork network shares its root (GitHub's `source`), also across renames and transfers.
    with ThreadPoolExecutor() as pool:
        roots = list(pool.map(lambda name: network_root(name, top), [target] + sorted(names)))
    if not all(roots) or roots[0] in roots[1:]:
        return None  # a failed lookup, or the same fork network
    return target


def pr_selector(args):
    """The positional PR selectors of a `gh pr` subcommand: words no flag ate."""
    return [a for i, a in enumerate(args)
            if not a.startswith("-") and (i == 0 or args[i - 1] not in ("-R", "--repo"))]


def gh_time(text):
    """gh's ISO 8601 timestamp ("...Z") as an aware datetime, or None when unparseable
    or missing a UTC designator (a naive value would crash the aware-vs-aware comparison)."""
    try:
        dt = datetime.fromisoformat(text.replace("Z", "+00:00"))
    except ValueError:
        return None
    return None if dt.tzinfo is None else dt


PR_READY_QUERY = ('query($i:ID!){node(id:$i){... on PullRequest{lastEditedAt createdAt'
                  ' headRefOid body isCrossRepository author{login __typename}'
                  ' labels(first:100){nodes{name}}'
                  ' commits(last:1){nodes{commit{committedDate}}}}}}')


def ready_block(pr_id, approved_oid, top, policy_commit):
    """Reason to block `gh pr ready` after the marker check passed, or None. One GraphQL
    query, pinned by the PR's own headRefOid (a value differing from the marker-approved
    oid means the PR moved between the two gh calls), drives both gates: the description
    must postdate the head commit (GitHub's updatedAt also moves on comments and pushed
    commits, so the body's own timestamps are compared, lastEditedAt with a createdAt
    fallback), and the live description and labels must satisfy the pr-writing
    conventions. Labels are capped at the first 100 (GitHub's page size); a PR with
    more is pathological and CI judges its full label set. None (fail open) when gh
    fails, the PR has no commits, a timestamp is unparseable, a committer date is in
    the future (a broken clock), or the PR is a fork — CI exempts fork PRs too."""
    out = gh_query(["api", "graphql", "-f", "query=" + PR_READY_QUERY,
                    "-f", "i=" + pr_id, "--jq", "."], top)
    try:
        node = json.loads(out)["data"]["node"] if out else None
    except (ValueError, KeyError, TypeError):
        return None
    if not isinstance(node, dict) or node.get("headRefOid") != approved_oid:
        return None
    commits = (node.get("commits") or {}).get("nodes") or []
    first = commits[0] if commits and isinstance(commits[0], dict) else {}
    times = [gh_time(node.get("lastEditedAt") or node.get("createdAt") or ""),
             gh_time((first.get("commit") or {}).get("committedDate") or "")]
    if None in times:
        return None
    if times[1] > datetime.now(timezone.utc) + COMMIT_DATE_SKEW:
        return None
    if times[0] < times[1]:
        return "the PR description was last edited before the PR's head commit and " \
               "may not match the pushed code. Re-verify the title and description " \
               "against the current diff, update or re-save it, then retry."
    if node.get("isCrossRepository"):
        return None  # another repository's PR: CI exempts fork PRs too
    author_node = node.get("author") or {}
    author = author_node.get("login") or ""
    labels = [l.get("name") for l in (node.get("labels") or {}).get("nodes") or []
              if isinstance(l, dict)]
    return conventions_reason(top, node.get("body"), labels, author=author,
                              is_bot=author_node.get("__typename") == "Bot",
                              policy_commit=policy_commit)


def network_root(name, top):
    """OWNER/REPO, lowercase, of the root of `name`'s fork network as GitHub resolves it
    (the repository itself when it is not a fork); None when gh fails."""
    out = gh_query(["api", "repos/" + name, "--jq", '.source.full_name // .full_name'], top)
    return out.lower() if out else None


def pr_text(rest, cwd):
    """(title, body, labels) that `gh pr create` will use, or None when unsure (CI checks
    those). Only a simple command with literal values is judged; as in gh, the last flag
    wins, --body-file beats --body, and explicit values beat a fill flag. Labels come
    from every -l/--label value, comma-split as gh does."""
    tokens = shell_words(_strip_shell_noise(rest))
    if tokens is None:
        return None
    parsed = parse_flags(first_command_args(tokens))
    if parsed is None:
        return None
    values, others = parsed
    if others - set(JUDGED_FLAGS) or "--recover" in values:
        return None
    title = last(values.get("--title"))
    body = last(values.get("--body"))
    body_file = last(values.get("--body-file"))
    if body_file is not None:
        try:  # also `-` (stdin): no such file, so the text is unknown
            with open(os.path.join(cwd, body_file), errors="replace") as f:
                body_text = f.read()
        except OSError:
            return None
    # The shell expands `$`/backticks before gh runs; file and commit text is literal.
    if any("$" in v or "`" in v for v in (title or "", "" if body_file else body or "")):
        return None
    if body_file is not None:
        body = body_text
    fills = others & set(FILL_FLAGS)
    if len(fills) > 1:
        return None
    if fills and (title is None or body is None):
        base = last(values.get("--base")) or configured_base(cwd)
        base = origin(base) if base else default_base(cwd)
        filled = autofill(cwd, base, fills.pop()) if base else None
        if filled is None:
            return None
        title = filled[0] if title is None else title
        body = filled[1] if body is None else body
    if title is None or body is None:
        return None
    labels = []
    labels_known = True
    for v in values.get("--label", []):
        # A quote character survives only when gh's CSV decoder will transform the
        # value; the comma split below would mispredict the resulting label set. The
        # title and body stay known, so the ticket check still runs; the conventions
        # agreement defers to CI on an unknown label set.
        if '"' in v:
            labels_known = False
            continue
        labels.extend(s for s in v.split(",") if s)
    return title, body, labels if labels_known else None


def ticket_reason(top, text, policy_ref):
    """None when the PR text references a ticket or cannot be known, else the block reason.
    Uses the policy commit's .github/scripts/check_pr_ticket.py, the script CI runs.
    `text` is pr_text's (title, body, labels), computed once for the ticket and
    conventions checks."""
    source = git_out(["show", policy_ref + ":.github/scripts/check_pr_ticket.py"], top)
    if source is None or text is None:
        return None
    env = {**os.environ, "PR_TITLE": text[0], "PR_BODY": text[1], "PR_AUTHOR": ""}
    res = subprocess.run([sys.executable, "-I", "-c", source], cwd=top, env=env,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if res.returncode != 1:
        return None
    return "the PR title and body reference no ticket. Add a Jira key (PROF-<n>) or a " \
           "GitHub issue (#<n>), e.g. in the template's JIRA line; CI checks the same."


def conventions_reason(top, body, labels, author="", is_bot=False, is_fork=False,
                       prefix="", policy_commit=None):
    """None when the description and labels satisfy the pr-writing conventions or cannot
    be known (CI checks those), else the block reason. Uses the policy commit's
    .github/scripts/check_pr_conventions.py, the script the CI PR conventions workflow
    runs, with the given state: at create time the flags alone, at ready/edit time the
    PR's live description and labels."""
    source = git_out(["show", policy_commit + ":.github/scripts/check_pr_conventions.py"], top)
    if source is None:
        return None  # the gate is not on the default branch yet
    env = {**os.environ, "PR_BODY": body or "", "PR_LABELS": json.dumps(labels or []),
           "PR_AUTHOR": author or "", "PR_IS_BOT": "true" if is_bot else "",
           "PR_IS_FORK": "true" if is_fork else ""}
    res = subprocess.run([sys.executable, "-I", "-c", source], cwd=top, env=env,
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if res.returncode != 1:
        return None  # 0 valid; any other exit is a script environment error: fail open
    return ("%sthe PR description violates the pr-writing conventions:\n%s\n"
            "Update the description or the human_review:* labels; the CI PR conventions "
            "workflow checks the same (see .agents/skills/pr-writing/SKILL.md)."
            % (prefix, res.stderr.decode(errors="replace").strip()))


def pre_repo(text):
    """The global `-R OWNER/REPO` gh accepts between `gh` and `pr`, or None. The
    segment must be made of global flags alone: an operator or a plain word (as in
    `gh api x -R evil/repo; gh pr edit ...`, where PR_CMD's lazy middle spans both
    commands) means the -R belongs to another command, and the edit stays gated."""
    body = text.strip()
    if not body.startswith("gh"):
        return None
    tokens = shell_words(body[2:])
    if tokens is None:
        return None
    # The matched subcommand (… pr edit) ends the segment; it is not a global flag.
    if len(tokens) >= 2 and tokens[-2] == "pr" and \
            tokens[-1] in ("create", "new", "ready", "edit"):
        tokens = tokens[:-2]
    repo, saw_repo, i = None, False, 0
    while i < len(tokens):
        t = tokens[i]
        if t in ("-R", "--repo"):
            i += 1
            if i == len(tokens):
                return None
            repo, saw_repo = tokens[i], True
        elif t.startswith("--repo="):
            repo, saw_repo = t[7:], True
        elif t.startswith("-R") and len(t) > 2:
            # -Ro/r and -R=o/r; the value passes through raw: gh resolves it, and the
            # query's PR url — not this parse — decides whose repository it is.
            repo, saw_repo = (t[3:] if t[2:3] == "=" else t[2:]), True
        elif t.startswith("-"):
            pass  # another global flag; gh takes no repository from it here
        else:
            return None  # a word or operator: not a pure global-flag segment
        i += 1
    return repo if saw_repo else None


def remote_urls(top):
    """Every fetch and push URL git uses for the checkout's remotes, after
    url.<base>.insteadOf/pushInsteadOf (one URL per line, possibly several per remote)."""
    urls = []
    for r in (git_out(["remote"], top) or "").split():
        for opts in (["--all"], ["--push", "--all"]):
            urls.extend((git_out(["remote", "get-url", *opts, r], top) or "").splitlines())
    return urls


def known_repo(name, top):
    """True for the protected repo or a matching remote, False for a certainly foreign
    repo, and None when uncertain. The caller uses gh's resolved PR URL, not -R."""
    n = name.strip().rstrip("/")
    if n.endswith(".git"):
        n = n[:-4]
    m = REMOTE_URL.fullmatch(n)  # scheme-qualified URLs (https://, ssh://git@, git@)
    if m:
        target = m.group(1).lower()
    else:
        host, sep, rest = n.partition("/")
        if not sep:
            return None
        if host.lower() in ("github.com", "www.github.com"):
            if re.fullmatch(r"[\w.-]+/[\w.-]+", rest):
                target = rest.lower()
            else:
                return None
        elif "." in host or ":" in host:
            return None  # Unrecognized host: the caller cannot exempt on this evidence.
        elif re.fullmatch(r"[\w.-]+/[\w.-]+", n):
            target = n.lower()  # bare owner/repo
        else:
            return None
    names = {PROTECTED_REPO.lower()}
    for url in remote_urls(top):
        mu = REMOTE_URL.fullmatch(url)
        if mu:
            names.add(mu.group(1).lower())
    return target in names


def origin_repo(top):
    """The bare owner/repo of the checkout's origin remote, or None when the URL is not
    a github.com URL. A fork checkout's origin names the fork, which is how a create
    command can know the PR it opens will be cross-repository."""
    url = git_out(["remote", "get-url", "origin"], top)
    m = url and REMOTE_URL.fullmatch(url)
    return m.group(1).lower() if m else None


def flag_repo(tokens):
    """The -R/--repo value of a `gh pr` argument list, value-aware (`-R o/r`, `-Ro/r`,
    `-R=o/r`, `--repo o/r`, `--repo=o/r`), gh taking the last one."""
    repo, i = None, 0
    while i < len(tokens):
        t = tokens[i]
        if t in ("-R", "--repo"):
            i += 1
            if i < len(tokens):
                repo = tokens[i]
        elif t.startswith("--repo="):
            repo = t[7:]
        elif t.startswith("-R=") and len(t) > 3:
            repo = t[3:]
        elif t.startswith("-R") and len(t) > 2:
            repo = t[2:]
        i += 1
    return repo


def edit_flags(tokens):
    """({long flag: [values]}, [selectors]) for a `gh pr edit` argument list, or None
    when a value flag lacks its value, or an unknown short flag or cluster appears — a
    command the parse cannot judge must not be gated on a guess."""
    tokens = first_command_args(tokens)
    values, selectors, i = {}, [], 0
    while i < len(tokens):
        t = tokens[i]
        if t.startswith("--"):
            name, eq, value = t.partition("=")
            if name in EDIT_VALUE_FLAGS:
                if not eq:
                    i += 1
                    if i == len(tokens):
                        return None
                    value = tokens[i]
                values.setdefault(name, []).append(value)
        elif t.startswith("-") and len(t) > 1:
            short = EDIT_SHORT.get(t[:2])
            if short is None:
                return None
            if t[2:3] == "=":  # pflag's -f=value spelling
                values.setdefault(short, []).append(t[3:])
            elif len(t) > 2:
                values.setdefault(short, []).append(t[2:])
            else:
                i += 1
                if i == len(tokens):
                    return None
                values.setdefault(short, []).append(tokens[i])
        else:
            selectors.append(t)
        i += 1
    return values, selectors


def edit_reason(top, cwd, args_text, pre_text, policy_commit=None):
    """Reason to block `gh pr edit`, or None. Only an edit that touches the description
    (--body/--body-file) or a human_review:* label (--add-label/--remove-label) is
    gated: those are the only inputs the conventions check reads, so an unrelated
    label edit cannot change the judged state. gh's resulting state is computed from
    the PR's live state and the flags, then judged by the conventions script exactly
    as CI judges the edited PR. A parse the hook cannot pin down fails open (CI checks
    the result); a PR gh cannot resolve blocks, because silently passing would let the
    edit land unjudged. An edit that certainly targets another repository is not this
    repo's policy."""
    tokens = shell_words(_strip_shell_noise(args_text))
    if tokens is None:
        return None
    parsed = edit_flags(tokens)
    if parsed is None:
        return None
    values, selectors = parsed
    # gh's -R may sit before `pr` (in `pre_text`, outside the flag parse) or after it;
    # only the segment before `pr` is scanned for a global -R, so a flag value like
    # --milestone "-R" can never be mistaken for the repository.
    repo = last(values.pop("--repo", [])) or pre_repo(pre_text)
    touches_body = "--body" in values or "--body-file" in values
    # Only human_review:* labels feed the conventions agreement; any other label edit
    # cannot change the judged state, so it passes without re-judging the description
    # (CI still re-validates the full state on the labeled/unlabeled events).
    review_labels = [v for v in values.get("--remove-label", []) + values.get("--add-label", [])
                     if any(part.startswith("human_review:") for part in v.split(","))]
    touches_labels = bool(review_labels)
    if not touches_body and not touches_labels:
        return None
    # The judged body, computed before anything else: a value the shell will expand
    # (not literal_value-literal) cannot be known before gh runs, so the edit fails
    # open instead of being judged on the pre-expansion text.
    body = None
    if "--body-file" in values:
        name = last(values.get("--body-file"))
        if name == "-":
            return None  # a stdin body cannot be known before the command runs
        try:
            with open(os.path.join(cwd, name), errors="replace") as f:
                body = f.read()
        except OSError:
            return None
    elif "--body" in values:
        body = last(values.get("--body"))
        # Same rule as pr_text: a value containing an expansion character cannot be
        # known before the shell runs, so the edit is left to CI instead of being
        # judged on the pre-expansion text. Blunt on purpose: telling quoted-literal
        # from expanded text needs a second, diverging parser.
        if "$" in body or "`" in body:
            return None
    for v in values.get("--remove-label", []) + values.get("--add-label", []):
        if "$" in v or "`" in v or '"' in v:
            return None  # a label the shell or gh's CSV decoder transforms: CI judges it
    if len(selectors) > 1:
        return None  # gh takes one selector; refuse the guess
    if any("$" in v or "`" in v for v in [*selectors, repo or "", pre_text]):
        return None  # shell-expanded targets cannot be resolved before the command runs
    gh_args = ["pr", "view", *selectors, "--json",
               "body,labels,author,url,isCrossRepository"]
    if repo:
        gh_args[2:2] = ["-R", repo]
    out = gh_query(gh_args, cwd)
    try:
        pr = json.loads(out) if out else None
    except ValueError:
        pr = None
    if not isinstance(pr, dict):
        return "cannot resolve the PR's current description and labels (gh failed); " \
               "retry when gh works, or edit on the web UI."
    # A fork PR's url names the upstream repository, so isCrossRepository is the only
    # fork signal; CI exempts fork PRs too. For a non-fork PR on another repository,
    # gh itself resolved the target, so the PR's url names it without any -R spelling
    # enumeration.
    if pr.get("isCrossRepository"):
        return None  # a fork PR: CI exempts fork PRs
    m_url = PR_URL.fullmatch(pr.get("url") or "")
    if m_url and known_repo(m_url.group(1), top) is False:
        return None  # another repository's non-fork PR
    if not touches_body:
        body = pr.get("body") or ""  # only the labels changed: judge the live description
    labels = {l.get("name") for l in pr.get("labels") or [] if isinstance(l, dict)}
    for v in values.get("--remove-label", []):
        labels -= set(v.split(","))
    for v in values.get("--add-label", []):
        labels |= set(v.split(","))
    labels.discard(None)
    labels.discard("")
    actor = pr.get("author") or {}
    # Raw GraphQL carries the actor type; gh pr view exports an is_bot boolean instead.
    is_bot = (actor["__typename"] == "Bot" if "__typename" in actor
              else actor.get("is_bot") is True)
    return conventions_reason(top, body, sorted(labels), author=actor.get("login") or "",
                              is_bot=is_bot, prefix="after this edit, ",
                              policy_commit=policy_commit)


def run_check(source, cwd, extra):
    # -I keeps the checkout root off sys.path, so planted stdlib-named files are not imported.
    return subprocess.run([sys.executable, "-I", "-c", source, "check", *extra], cwd=cwd,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def configured_base(cwd):
    """`branch.<current>.gh-merge-base`, which bare `gh pr create` prefers to the repo default."""
    ref = git_out(["symbolic-ref", "--quiet", "HEAD"], cwd)
    if not ref:
        return None
    return git_out(["config", "--get", "branch.%s.gh-merge-base" % ref[len("refs/heads/"):]], cwd)


def create_base(command, cwd):
    """(base, error) for `gh pr create`: its --base, else the branch's gh-merge-base, else
    None for the repo default; error when the command names several bases."""
    bases = {origin(m.group(2)) for m in BASE_FLAG.finditer(command)}
    if len(bases) > 1:
        return None, "the command names several bases (%s)." % ", ".join(sorted(bases))
    base = bases.pop() if bases else configured_base(cwd)
    return (origin(base) if base else None), None


def default_base(cwd):
    """origin/<the repo's default branch> from GitHub, or None when gh fails."""
    default = gh_query(["repo", "view", "--json", "defaultBranchRef", "-q",
                        ".defaultBranchRef.name"], cwd)
    return origin(default) if default else None


def evaluate(source, cwd, sub, args, command, pre, policy_commit=None):
    """Return None to allow, else the reason to block."""
    if sub == "ready":
        # The repo flag may sit before `pr` (a global -R, from the strict pre-pr
        # segment) or after it (a value-aware scan of the subcommand's args).
        # gh applies the last -R: the post-pr flag wins over the global one.
        target = ready_target(args, flag_repo(args) or pre_repo(pre), cwd)
        if target is None:
            return "cannot resolve the PR's head commit (gh failed); retry when gh works."
        number, pr_id, approved_oid, extra = target
    else:
        if HEAD_FLAG.search(command):
            return "--head names a branch other than the checkout's.\n" \
                   "Run `gh pr create` from that branch's worktree without --head."
        base, error = create_base(command, cwd)
        if error:
            return error
        extra = ["--base", base] if base else []
    res = run_check(source, cwd, extra)
    if res.returncode == 0 and sub == "create" and not extra:
        # Only a passing check pays for the default-branch lookup.
        default = default_base(cwd)
        if default:
            res = run_check(source, cwd, ["--base", default])
    if res.returncode == 0 and sub == "ready":
        # The probe reuses the PR gh itself resolved (ready_target's node id and the oid
        # the marker check approved), so no second URL/flag parse can disagree with it.
        return ready_block(pr_id, approved_oid, cwd, policy_commit)
    if res.returncode == 0:
        return None
    reason = res.stderr.decode(errors="replace").strip()
    if res.returncode == 1:
        return "%s\nRun the pre-pr-review skill, then retry." % reason
    return "cannot check the review marker: %s\nRerunning the review will not help." % reason


def main():
    try:
        payload = json.load(sys.stdin)
    except ValueError:
        return 0
    # Join backslash-continued lines so `gh pr \<newline> create` is one line to the regexes.
    typed = payload.get("tool_input", {}).get("command", "")
    command = typed.replace("\\\n", " ")
    matches = list(PR_CMD.finditer(command))
    if not matches:
        return 0
    gated = []
    for m in matches:
        sub = "create" if m.group(1) == "new" else m.group(1)
        args = words(m.group(2))
        if sub == "ready" and "--undo" in args:
            continue
        gated.append((m, sub, args))
    if not gated:
        return 0
    project = os.environ.get("CLAUDE_PROJECT_DIR") or os.getcwd()
    top = git_out(["rev-parse", "--show-toplevel"], payload.get("cwd") or os.getcwd())
    common = top and git_out(["rev-parse", "--path-format=absolute", "--git-common-dir"], top)
    if not common or common != git_out(["rev-parse", "--path-format=absolute",
                                        "--git-common-dir"], project):
        return 0  # another repository, or not a git checkout: not this repo's policy
    # Canonical upstream's script, never the checkout's or a fork's: branch/fork may be untrusted.
    policy_commit, hint = trusted_policy_commit(top)
    source = (git_out(["show", policy_commit + ":utils/review-marker.py"], top)
              if policy_commit else None)
    if policy_commit is not None and source is None:
        return 0  # canonical ref exists at a pre-gate commit lacking the gate
    if foreign_target(typed, top):
        return 0  # a PR in another repository: not this repo's policy
    gate_text = strip_quoted_literals(typed)
    if policy_commit is None:
        print("Blocked `gh pr`: canonical policy ref is missing; fetch it first (%s)."
              % hint, file=sys.stderr)
        return 2
    for m, sub, args in gated:
        if DIR_CHANGE.search(gate_text):
            reason = "the command may act on another checkout (cd, pushd, env -C or " \
                     "GIT_DIR).\nRun `gh pr %s` from the branch's worktree without it." % sub
        elif GIT_STATE_CHANGE.search(gate_text):
            reason = "the command also changes git state (commit, switch, rebase, ...), " \
                     "which the check cannot see beforehand.\nRun `gh pr %s` as its own " \
                     "command." % sub
        elif REDIRECTION_SUBST.search(gate_text):
            reason = "the redirection runs a command substitution, which the check " \
                     "cannot see beforehand.\nRun the substitution as its own command."
        elif redirect_substitution(typed):
            reason = "the redirection runs a command substitution, which the check " \
                     "cannot see beforehand.\nRun the substitution as its own command."
        else:
            if sub == "edit":
                # From the flags to the end: a quoted body may span lines. The prefix
                # (`gh [-R o/r] pr edit`) is passed separately for the global -R.
                reason = edit_reason(top, payload.get("cwd") or os.getcwd(),
                                     command[m.start(2):],
                                     command[m.start(0):m.start(2)], policy_commit)
            else:
                reason = evaluate(source, top, sub, args, command,
                                  command[m.start(0):m.start(2)], policy_commit)
                if not reason and sub == "create":
                    # From the flags to the end: a quoted body may span lines.
                    text = pr_text(command[m.start(2):], payload.get("cwd") or os.getcwd())
                    reason = ticket_reason(top, text, policy_commit)
                    if reason is None and text is not None:
                        # A label the shell will expand cannot be judged before gh runs:
                        # the conventions agreement fails open to CI, but the ticket
                        # check above still ran on the known title and body.
                        # A fork checkout's origin names the fork, so the PR it opens
                        # is cross-repository and CI exempts it like a fork PR.
                        org = origin_repo(top)
                        is_fork = org is not None and org != PROTECTED_REPO.lower()
                        if text[2] is not None and \
                                not any("$" in v or "`" in v for v in text[2]) and not is_fork:
                            reason = conventions_reason(top, text[1], text[2],
                                                        policy_commit=policy_commit)
                            if reason:
                                # A contributor who cloned upstream may accept gh's fork
                                # prompt at create time; CI exempts fork PRs, so this
                                # block does not apply to the PR that prompt creates.
                                reason += ("\nCreating a fork PR (gh's fork prompt)? CI "
                                           "exempts fork PRs from this check.")
        if reason:
            print("Blocked `gh pr %s`: %s" % (sub, reason), file=sys.stderr)
            return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
