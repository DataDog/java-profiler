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
import shutil
import subprocess
import sys
import tempfile

_MD_EXTS = (".md", ".markdown")
# Digest-pinned checker: a modified checker is never executed (an untrusted branch
# could otherwise turn any markdown write into arbitrary code execution). The worktree
# copy runs only when it matches this digest; otherwise origin/main's blob runs if it
# matches; otherwise the check is skipped with a diagnostic. Update the digest whenever
# utils/check-doc-links.py changes (test_doc_links_guard.sh fails on drift).
CHECKER_SHA256 = "2e30adff57d6b2264c97ec9eaa4785fbeed801c590c01bfef64439de9eee3228"
TRUSTED_REF = "refs/remotes/origin/main"
CHECKER_TIMEOUT = 15  # seconds


def _resulting_content(tool_name, tool_input, incoming_path):
    """The document the tool call would produce, or None when it cannot be determined."""
    if tool_name == "Write":
        content = tool_input.get("content")
        return content if isinstance(content, str) else None
    # Edit/MultiEdit: check the resulting file, never just the introduced fragment —
    # a fragment's code fences balance against the surrounding file, so fragment-only
    # checking false-blocks valid edits and misses breaks formed by the combination.
    try:
        with open(incoming_path, encoding="utf-8") as fh:
            content = fh.read()
    except OSError:
        return None  # unreadable target: allow, the edit call itself will fail
    if tool_name == "Edit":
        edits = [tool_input]
    else:
        edits = tool_input.get("edits") or []
    for edit in edits:
        old = edit.get("old_string")
        if not isinstance(old, str) or old not in content:
            return None  # cannot reconstruct the result: allow, the edit call will fail
        # Claude Code's Edit replaces every occurrence under replace_all; otherwise
        # only the first (the tool contracts require a unique match).
        count = content.count(old) if edit.get("replace_all") else 1
        content = content.replace(old, edit.get("new_string", ""), count)
    return content


def _unavailable(reason):
    """Report a checker run that yielded no verdict; the write is still allowed."""
    print("doc-links guard: check unavailable: " + reason[:2048], file=sys.stderr)
    return 0


def worktree_path(root):
    return os.path.join(root, "utils", "check-doc-links.py")


def _checker_file(root):
    """Path to a staged python file whose bytes hash to the pinned digest, or None
    when neither the worktree copy nor origin/main's blob matches. The verified
    bytes are staged and executed from the staging copy, never from the worktree
    path: hashing a path and executing that path leaves a window where a
    concurrent writer swaps the file between the two."""
    bytes_blob = None
    try:
        with open(worktree_path(root), "rb") as fh:
            bytes_blob = fh.read()
    except OSError:
        bytes_blob = None  # unreadable worktree checker: fall through to the origin/main blob
    if bytes_blob is None or hashlib.sha256(bytes_blob).hexdigest() != CHECKER_SHA256:
        try:
            res = subprocess.run(
                ["git", "-C", root, "show", TRUSTED_REF + ":utils/check-doc-links.py"],
                stdout=subprocess.PIPE, check=True, timeout=10)
        except (OSError, subprocess.CalledProcessError, subprocess.TimeoutExpired):
            res = None
        if res is not None and hashlib.sha256(res.stdout).hexdigest() == CHECKER_SHA256:
            bytes_blob = res.stdout
        else:
            print("doc-links guard: no checker matching the pinned digest; doc-link check skipped",
                  file=sys.stderr)
            return None
    # stdin carries the document, so the verified bytes are staged on disk; a staging
    # failure must skip the check, not wedge the agent
    try:
        dirpath = tempfile.mkdtemp(prefix="doc-links-checker-")
        path = os.path.join(dirpath, "check-doc-links.py")
        with open(path, "wb") as fh:
            fh.write(bytes_blob)
        return path
    except OSError:
        print("doc-links guard: checker staging failed; doc-link check skipped", file=sys.stderr)
        return None


def setup_hint():
    """Show an optional setup notice without loading or installing the parser."""
    root = os.path.expanduser("~/.local/share/ddprof/guard-parsers")
    wheels = ("markdown_it_py-4.4.0-py3-none-any.whl", "mdurl-0.1.2-py3-none-any.whl")
    if not all(os.path.isfile(os.path.join(root, wheel)) for wheel in wheels):
        print(json.dumps({"systemMessage": "Optional java-profiler Markdown check not installed. "
                          "From a trusted checkout, you can enable it with "
                          "`python3 -I utils/install-guard-parsers.py --markdown-only`."}))
    return 0


def main():
    try:
        payload = json.load(sys.stdin)
    except ValueError:
        return 0
    tool_input = payload.get("tool_input") or {}
    path = tool_input.get("file_path") or tool_input.get("path")
    if not path or not str(path).lower().endswith(_MD_EXTS):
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
    if not os.path.isabs(incoming_path):
        base = os.environ.get("CLAUDE_PROJECT_DIR") or os.getcwd()
        incoming_path = os.path.join(base, incoming_path)
    # realpath before the containment test: macOS reports /var for /private/var and
    # the two spellings must agree, like the pi adapter
    try:
        incoming_path = os.path.realpath(incoming_path)
    except OSError:
        return 0  # unresolvable target: the write call itself will fail
    rel = os.path.relpath(incoming_path, root)
    # "..notes" is a file whose name starts with dots, not an outside path
    if rel == ".." or rel.startswith(".." + os.sep) or os.path.isabs(rel):
        return 0  # outside the checkout
    content = _resulting_content(payload.get("tool_name"), tool_input, incoming_path)
    if not content:
        return 0
    checker = _checker_file(root)
    if checker is None:
        return 0  # untrusted checker: skip rather than execute
    # "./" keeps a root-level "-notes.md" from being parsed as an option
    rel_arg = "./" + rel if rel.startswith("-") else rel
    try:
        res = subprocess.run(
            # -I: no PYTHON* variables, user site or script directory on sys.path, so a
            # PYTHONPATH naming an untrusted checkout cannot shadow a stdlib module
            ["python3", "-I", checker, "--root", root, "--check-file", rel_arg],
            cwd=root, input=content, text=True, capture_output=True, timeout=CHECKER_TIMEOUT)
    except subprocess.TimeoutExpired:
        return _unavailable(f"checker timed out after {CHECKER_TIMEOUT}s")
    except OSError as exc:
        return _unavailable(f"checker did not run: {exc}")
    finally:
        shutil.rmtree(os.path.dirname(checker), ignore_errors=True)
    if res.returncode == 1:
        # --check-file reports every violation in the whole document, pre-existing ones too
        sys.stderr.write("Blocked: the resulting document contains doc-link violations.\n" + res.stdout)
        return 2
    if res.returncode == 2:
        return _unavailable(res.stderr.strip())
    if res.returncode < 0:
        return _unavailable(f"checker terminated by signal {-res.returncode}")
    if res.returncode != 0:
        return _unavailable(f"checker exited with status {res.returncode}: {res.stderr.strip()}")
    return 0


if __name__ == "__main__":
    sys.exit(setup_hint() if sys.argv[1:] == ["--setup-hint"] else main())
