#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Claude Code PreToolUse adapter for the doc-links write guard.

Reads the hook payload from stdin, reconstructs the document a Write/Edit/MultiEdit
would produce, and runs utils/check-doc-links.py --check-file on it. Exit 2 blocks
the tool call with the checker's violations as feedback; exit 0 allows. A floor, not
a sandbox: bash rewrites bypass it, and a checker run without a verdict (environment
error, launch failure, timeout, signal) must not wedge the agent, so it allows and
reports the reason on stderr.

Enable the project hook only in a trusted checkout. Isolated Python startup does not
verify this adapter; the digest covers only the checker it selects.
"""
import hashlib
import json
import os
import select
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
import time

_MD_EXTS = (".md", ".markdown")
# Digest-pinned checker: a modified checker is never executed (an untrusted branch
# could otherwise turn any markdown write into arbitrary code execution). The worktree
# copy runs only when it matches this digest; otherwise origin/main's blob runs if it
# matches; otherwise the check is skipped with a diagnostic. Update the digest whenever
# utils/check-doc-links.py changes (test_doc_links_guard.sh fails on drift).
CHECKER_SHA256 = "fe551d1605b0b7938a554af8371bb21dfeb88df2f25a8a2c784288a0901c52f3"
TRUSTED_REF = "refs/remotes/origin/main"
CHECKER_TIMEOUT = 15  # seconds; the checker bounds its own git calls to 10s
# The checker scripts stay orders of magnitude below this; anything larger is treated
# as a mismatch (checker) or an unsupported preview (document) instead of a full read.
_CHECKER_SIZE_LIMIT = 4 << 20
_PREVIEW_LIMIT = 8 << 20
# A violation verdict always carries doc:line diagnostics; a bare exit 1 without them
# is a checker failure, never a reason to block.
_VIOLATION_MARKERS = (": broken link ", ": unclosed code fence")


class PreviewUnavailable(Exception):
    """The document a call would produce cannot be determined; the write is allowed."""


def _read_regular(path, limit):
    """At most limit+1 bytes of a regular file, opened nonblocking so a swapped-in
    named pipe cannot hang the hook; None when the entry is not a regular file."""
    flags = os.O_RDONLY
    if hasattr(os, "O_NONBLOCK"):
        flags |= os.O_NONBLOCK
    try:
        fd = os.open(path, flags)
    except OSError:
        return None
    try:
        if not stat.S_ISREG(os.fstat(fd).st_mode):
            return None
        chunks = []
        remaining = limit + 1
        while remaining > 0:
            chunk = os.read(fd, min(1 << 16, remaining))
            if not chunk:
                break
            chunks.append(chunk)
            remaining -= len(chunk)
        return b"".join(chunks)
    except OSError:
        return None
    finally:
        os.close(fd)


def _replace_bounded(content, old, new, replace_all):
    """Single-pass replacement with a projected-size cap: a replace_all preview grows
    with matches times replacement size, so it is checked before each append."""
    if not old:
        # an empty old_string can never match a real edit; without this guard the
        # replace loop below would spin on the same offset forever
        raise PreviewUnavailable("the edit carries an empty old_string")
    out = []
    total = 0
    pos = 0
    while True:
        idx = content.find(old, pos)
        if idx < 0:
            out.append(content[pos:])
            return "".join(out)
        out.append(content[pos:idx])
        out.append(new)
        total += (idx - pos) + len(new)
        if total > _PREVIEW_LIMIT:
            raise PreviewUnavailable(f"the edit preview would exceed {_PREVIEW_LIMIT} bytes")
        pos = idx + len(old)
        if not replace_all:
            out.append(content[pos:])
            return "".join(out)


def _resulting_content(tool_name, tool_input, incoming_path):
    """The document the tool call would produce, or None when it cannot be determined."""
    if tool_name == "Write":
        content = tool_input.get("content")
        return content if isinstance(content, str) else None
    # Edit/MultiEdit: check the resulting file, never just the introduced fragment —
    # a fragment's code fences balance against the surrounding file, so fragment-only
    # checking false-blocks valid edits and misses breaks formed by the combination.
    blob = _read_regular(incoming_path, _PREVIEW_LIMIT)
    if blob is None:
        raise PreviewUnavailable(f"edit target is not a readable regular file: {incoming_path}")
    if len(blob) > _PREVIEW_LIMIT:
        raise PreviewUnavailable(f"edit target exceeds the {_PREVIEW_LIMIT}-byte preview limit")
    # Invalid UTF-8 decodes with replacement: if the edit tool accepts the file at all,
    # its old_string then cannot match the replaced text and the edit fails anyway.
    content = blob.decode("utf-8", "replace")
    if tool_name == "Edit":
        edits = [tool_input]
    else:
        edits = tool_input.get("edits") or []
    for edit in edits:
        if not isinstance(edit, dict):
            return None  # malformed payload: allow, the edit call itself will fail
        old = edit.get("old_string")
        new = edit.get("new_string", "")
        if not isinstance(old, str) or not isinstance(new, str) or old not in content:
            return None  # cannot reconstruct the result: allow, the edit call will fail
        # Claude Code's Edit replaces every occurrence under replace_all; otherwise
        # only the first (the tool contracts require a unique match).
        content = _replace_bounded(content, old, new,
                                   bool(edit.get("replace_all")))
    return content


def _unavailable(reason):
    """Report a checker run that yielded no verdict; the write is still allowed."""
    print("doc-links guard: check unavailable: " + reason[:2048], file=sys.stderr)
    return 0


def worktree_path(root):
    return os.path.join(root, "utils", "check-doc-links.py")


def _checker_file(root):
    """(staged path, staging dir) whose bytes hash to the pinned digest, or (None, None)
    when neither the worktree copy nor origin/main's blob matches. The verified
    bytes are staged and executed from the staging copy, never from the worktree
    path: hashing a path and executing that path leaves a window where a
    concurrent writer swaps the file between the two. Both reads are size-bounded:
    a damaged or oversized candidate is a mismatch, not a full read into memory."""
    bytes_blob = _read_regular(worktree_path(root), _CHECKER_SIZE_LIMIT)
    if bytes_blob is None or len(bytes_blob) > _CHECKER_SIZE_LIMIT or \
            hashlib.sha256(bytes_blob).hexdigest() != CHECKER_SHA256:
        bytes_blob = _trusted_blob(root)
        if bytes_blob is None:
            print("doc-links guard: no checker matching the pinned digest; doc-link check skipped",
                  file=sys.stderr)
            return None, None
    # stdin carries the document, so the verified bytes are staged on disk; a staging
    # failure must skip the check, not wedge the agent
    try:
        dirpath = tempfile.mkdtemp(prefix="doc-links-checker-")
        path = os.path.join(dirpath, "check-doc-links.py")
        with open(path, "wb") as fh:
            fh.write(bytes_blob)
        return path, dirpath
    except OSError:
        print("doc-links guard: checker staging failed; doc-link check skipped", file=sys.stderr)
        return None, None


def _trusted_blob(root):
    """origin/main's checker blob, read with a hard byte cap under a wall-clock
    deadline so a stalled or oversized git show can neither hang the hook nor exhaust
    its memory before the digest check."""
    try:
        proc = subprocess.Popen(
            ["git", "-C", root, "show", TRUSTED_REF + ":utils/check-doc-links.py"],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    except OSError:
        return None
    # select with the remaining budget bounds each wait; os.read returns whatever the
    # pipe holds, so a slow-drip git still ends when the deadline passes
    deadline = time.monotonic() + 10
    chunks = []
    total = 0
    fd = proc.stdout.fileno()
    try:
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                break
            ready, _, _ = select.select([fd], [], [], remaining)
            if not ready:
                break  # deadline expired
            chunk = os.read(fd, 1 << 16)
            if not chunk:
                break
            chunks.append(chunk)
            total += len(chunk)
            if total > _CHECKER_SIZE_LIMIT:
                break  # oversized: rejected by the length check below
    except OSError:
        chunks = []
    try:
        proc.kill()
        # a killed checker can still be flushing; reap it without surfacing the
        # reaper's own failures — the missing output below already fails the check
        proc.communicate(timeout=5)
    except (OSError, subprocess.TimeoutExpired, ValueError):
        pass
    if not chunks:
        return None
    blob = b"".join(chunks)
    if len(blob) > _CHECKER_SIZE_LIMIT:
        return None
    if hashlib.sha256(blob).hexdigest() != CHECKER_SHA256:
        return None
    return blob


def setup_hint():
    """Show an optional setup notice without loading or installing the parser."""
    root = os.path.expanduser("~/.local/share/ddprof/guard-parsers")
    wheels = ("markdown_it_py-4.4.0-py3-none-any.whl", "mdurl-0.1.2-py3-none-any.whl")
    if not all(os.path.isfile(os.path.join(root, wheel)) for wheel in wheels):
        print(json.dumps({"systemMessage": "Optional java-profiler Markdown check not installed. "
                          "From a trusted checkout, you can enable it with "
                          "`python3 -I utils/install-guard-parsers.py --markdown-only`."}))
    return 0


def _run_checker(root, rel_arg, content):
    """Run the staged checker; returns (verdict|None, unavailable-reason|None)."""
    checker, dirpath = _checker_file(root)
    if checker is None:
        return None, "no checker matching the pinned digest"
    try:
        proc = subprocess.Popen(
            # -I: no PYTHON* variables, user site or script directory on sys.path, so a
            # PYTHONPATH naming an untrusted checkout cannot shadow a stdlib module
            ["python3", "-I", checker, "--root", root, "--check-file", rel_arg],
            cwd=root, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, start_new_session=True)
    except OSError as exc:
        _discard(dirpath)
        return None, f"checker did not run: {exc}"
    try:
        stdout, stderr = proc.communicate(content.encode("utf-8"), timeout=CHECKER_TIMEOUT)
    except subprocess.TimeoutExpired:
        # start_new_session puts the checker in its own process group: kill the whole
        # group so a git child outliving the checker is reaped even on this path
        try:
            os.killpg(os.getpgid(proc.pid), signal.SIGKILL)
        except OSError:
            proc.kill()
        proc.communicate()
        _discard(dirpath)
        return None, f"checker timed out after {CHECKER_TIMEOUT}s"
    _discard(dirpath)
    if proc.returncode == 1:
        text = stdout.decode("utf-8", "replace")
        if not any(marker in text for marker in _VIOLATION_MARKERS):
            return None, "checker reported a violation status without a violation diagnostic"
        return ("violation", text), None
    if proc.returncode == 2:
        return None, stderr.decode("utf-8", "replace").strip()
    if proc.returncode < 0:
        return None, f"checker terminated by signal {-proc.returncode}"
    if proc.returncode != 0:
        return None, f"checker exited with status {proc.returncode}: {stderr.decode('utf-8', 'replace').strip()}"
    return ("clean", ""), None


def _discard(dirpath):
    shutil.rmtree(dirpath, ignore_errors=True)


def main():
    try:
        payload = json.load(sys.stdin)
    except ValueError:
        return 0
    tool_input = payload.get("tool_input") or {}
    path = tool_input.get("file_path") or tool_input.get("path")
    if not path:
        return 0
    root = os.environ.get("CLAUDE_PROJECT_DIR") or os.path.dirname(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    # macOS reports /var for /private/var: both sides go through realpath so the
    # containment comparison sees one spelling, like the pi adapter
    root = os.path.realpath(root)
    # Claude Code expands ~ against the home directory; the guard must resolve the
    # same target or its containment decision answers a different path. Only the bare
    # and ~/ forms: os.path.expanduser would also rewrite ~user, which the tools do not
    incoming_path = str(path)
    if incoming_path == "~" or incoming_path.startswith("~/"):
        # [1:] keeps the leading slash and os.path.join would discard the home prefix
        incoming_path = os.path.join(os.path.expanduser("~"), incoming_path[2:])
    # Relative tool paths are resolved against the payload's cwd — the directory the
    # edit tool itself anchors them at — with the project dir as fallback.
    if not os.path.isabs(incoming_path):
        base = payload.get("cwd") or os.environ.get("CLAUDE_PROJECT_DIR") or os.getcwd()
        incoming_path = os.path.join(str(base), incoming_path)
    # realpath before the containment test: macOS reports /var for /private/var and
    # the two spellings must agree, like the pi adapter
    try:
        incoming_path = os.path.realpath(incoming_path)
    except OSError:
        return 0  # unresolvable target: the write call itself will fail
    # The Markdown test applies to the canonical path as well as the name the tool
    # passed: an edit through a suffixless alias to a Markdown file is an edit of
    # Markdown.
    if not str(path).lower().endswith(_MD_EXTS) and \
            not incoming_path.lower().endswith(_MD_EXTS):
        return 0
    rel = os.path.relpath(incoming_path, root)
    # "..notes" is a file whose name starts with dots, not an outside path
    if rel == ".." or rel.startswith(".." + os.sep) or os.path.isabs(rel):
        return 0  # outside the checkout
    try:
        content = _resulting_content(payload.get("tool_name"), tool_input, incoming_path)
    except PreviewUnavailable as exc:
        return _unavailable(str(exc))
    if not content:
        return 0
    # "./" keeps a root-level "-notes.md" from being parsed as an option
    rel_arg = "./" + rel if rel.startswith("-") else rel
    verdict, unavailable = _run_checker(root, rel_arg, content)
    if unavailable == "no checker matching the pinned digest":
        return 0  # already diagnosed by _checker_file; skip rather than execute
    if unavailable is not None:
        return _unavailable(unavailable)
    if verdict[0] == "violation":
        # --check-file reports every violation in the whole document, pre-existing ones too
        sys.stderr.write("Blocked: the resulting document contains doc-link violations.\n"
                         + verdict[1])
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(setup_hint() if sys.argv[1:] == ["--setup-hint"] else main())
