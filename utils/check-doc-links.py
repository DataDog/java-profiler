#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Check repository-relative Markdown links and images with a CommonMark parser.

Also checks HTML href/src, unused reference definitions, and unclosed fences.
Markdown diagnostics identify the containing block's first line. Run
`python3 -I utils/install-guard-parsers.py --markdown-only` to install the parser.
Exit codes: 0 clean, 1 violations, 2 environment error or self-test failure.
"""

import argparse
import errno
from html.parser import HTMLParser
import os
from pathlib import Path
import posixpath
import re
import subprocess
import sys
from urllib.parse import unquote

KNOWN_BROKEN = {
    ("test-validation/README.md", "../test-apps/README.md"),
    ("test-validation/README.md", "./.gitlab/dd-trace-integration/.gitlab-ci.yml"),
}
PARSER_WHEELS = ("markdown_it_py-4.4.0-py3-none-any.whl", "mdurl-0.1.2-py3-none-any.whl")
_SCHEME = re.compile(r"^[a-zA-Z][a-zA-Z0-9+.\-]*:")
# Stay below the adapters' subprocess output buffers even for multibyte diagnostics.
_WRITE_MAX_DIAGNOSTICS = 32
_WRITE_MAX_LINE_CHARS = 2048


def markdown_parser():
    root = Path.home() / ".local/share/ddprof/guard-parsers"
    paths = [root / wheel for wheel in PARSER_WHEELS]
    if not all(p.is_file() for p in paths):
        raise ImportError("install with: python3 -I utils/install-guard-parsers.py --markdown-only")
    sys.path[:0] = map(str, paths)
    from markdown_it import MarkdownIt
    from markdown_it.rules_block import fence

    def check_fence(state, start, end, silent):
        matched = fence(state, start, end, silent)
        if matched and not silent:
            # Only a closed fence omits its last parsed line from token.content.
            consumed = state.getLines(start + 1, state.line, state.sCount[start], True)
            if state.tokens[-1].content == consumed:
                state.env.setdefault("unclosed_fences", []).append(start + 1)
        return matched

    md = MarkdownIt("commonmark", {"store_labels": True}).enable("table")
    md.block.ruler.at("fence", check_fence, {"alt": ["paragraph", "reference", "blockquote", "list"]})
    return md


class HtmlLinks(HTMLParser):
    """Read attributes from HTML nodes without treating comments or code as markup."""

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.links = []

    def handle_starttag(self, tag, attrs):
        self.links.extend((self.getpos()[0], key, value) for key, value in attrs
                          if key in ("href", "src") and value is not None)


def document(parser, text):
    """Return link destinations and unclosed-fence lines from one parse."""
    env = {}
    tokens = parser.parse(text, env)
    links = [(ref["map"][0] + 1, "reference definition", ref["href"])
             for ref in [*env.get("references", {}).values(), *env.get("duplicate_refs", [])]]
    line = 1
    for block in tokens:
        if block.map:
            line = block.map[0] + 1
        todo = [(block, line)]
        while todo:
            token, start = todo.pop()
            if token.type in ("link_open", "image") and "label" not in token.meta:
                dest = token.attrGet("src" if token.type == "image" else "href")
                if dest is not None:
                    links.append((start, token.type, dest))
            if token.type in ("html_inline", "html_block"):
                html = HtmlLinks()
                html.feed(token.content)
                html.close()
                links.extend((start + (offset - 1 if token.type == "html_block" else 0), key, value)
                             for offset, key, value in html.links)
            todo.extend((child, start) for child in reversed(token.children or ()))
    return sorted(links, key=lambda link: link[0]), env.get("unclosed_fences", [])


def resolve(doc, href):
    """Resolve a parsed href; split URL syntax before decoding filename escapes."""
    if _SCHEME.match(href) or href.startswith("//"):
        return None
    path = unquote(re.split(r"[#?]", href, maxsplit=1)[0])
    if not path:
        return None
    if href.startswith("/"):
        return posixpath.normpath(path.lstrip("/") or ".")
    return posixpath.normpath(posixpath.join(posixpath.dirname(doc), path))


def listed_paths(root, candidates=None):
    """List actual checkout files; use a bounded pathspec query when practical."""
    argv = ["git", "-C", root, "ls-files", "-z", "--cached", "--others", "--exclude-standard"]
    specs = []
    if candidates is not None:
        specs = [":(literal)" + c for c in sorted(candidates) if c != "." and c != ".."
                 and not c.startswith(("../", "/")) and "\0" not in c and len(os.fsencode(c)) <= 4096]
        if not specs:
            return set()
    if specs and len(specs) <= 128 and sum(len(os.fsencode(s)) + 1 for s in specs) < 32768:
        try:
            output = subprocess.check_output([*argv, "--", *specs])
        except OSError as exc:
            if exc.errno != errno.E2BIG:
                raise
            output = subprocess.check_output(argv)
    else:
        output = subprocess.check_output(argv)
    listed = {os.fsdecode(p) for p in output.split(b"\0") if p}
    return {p for p in listed if os.path.exists(os.path.join(root, p))}


def violations(documents, paths, include_stale=True):
    """Check files and listed directory ancestors, consuming each exception once."""
    dirs = {"."}
    for name in paths:
        parent = posixpath.dirname(name)
        while parent and parent not in dirs:
            dirs.add(parent)
            parent = posixpath.dirname(parent)
    exempted = set()
    for doc, (links, fences) in documents.items():
        for line, label, href in links:
            path = resolve(doc, href)
            if path is None or path in paths or path in dirs:
                continue
            key = (doc, href)
            if key in KNOWN_BROKEN and key not in exempted:
                exempted.add(key)
                continue
            yield f"{doc}:{line}: broken link {href!r} ({label}, no such path in the repository)"
        for line in fences:
            yield f"{doc}:{line}: unclosed code fence"
    if include_stale:
        for doc, href in sorted(KNOWN_BROKEN - exempted):
            yield f"{doc}: KNOWN_BROKEN entry {href!r} is no longer broken; remove it"


def self_test(parser):
    """Exercise the production token traversal with positive and negative fixtures."""
    text = ("paragraph\n" * 16 + "[wrapped](\r\nMissing.md)\r\n\n"
            "<img\n SRC='absent.png'>\n\n[ref]:\n  ref.md\n\n[ref]\n\n"
            "<!-- [hidden](comment.md) -->\n\n> ```\n> [hidden](quoted.md)\n> ```\n\n"
            "    [hidden](indent.md)\n\n`[hidden](inline.md)`\n\n"
            "[broken](<not-a-link.md>\n\n[ok](<two words.md>)\n\n"
            "[![nested](nested.png)](outer.md)\n\n```bash\n[hidden](fenced.md)\n")
    links, fences = document(parser, text)
    return ([href for _, _, href in links] ==
            ["Missing.md", "absent.png", "ref.md", "two%20words.md", "outer.md", "nested.png"]
            and fences == [len(text.splitlines()) - 1]
            and resolve("doc/A.md", "same%23file.md#fragment") == "doc/same#file.md"
            and resolve("doc/A.md", "/README.md") == "README.md"
            and resolve("doc/A.md", "//example.com/elsewhere") is None)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", default=str(Path(__file__).resolve().parent.parent), help="checkout root")
    ap.add_argument("--check-file", metavar="DOC", help="check a proposed document on stdin")
    args = ap.parse_args()
    try:
        parser = markdown_parser()
        if not self_test(parser):
            print("doc links: self-test failed", file=sys.stderr)
            return 2
        if args.check_file is not None:
            doc = posixpath.normpath(args.check_file)
            if os.path.isabs(doc):
                doc = os.path.relpath(doc, args.root)
            parsed = document(parser, sys.stdin.read())
            candidates = {p for _, _, href in parsed[0] if (p := resolve(doc, href)) is not None}
            paths = listed_paths(args.root, candidates) | {doc}
            lines = violations({doc: parsed}, paths, include_stale=False)
        else:
            paths = listed_paths(args.root)
            docs = {}
            for doc in sorted(paths):
                full = Path(args.root) / doc
                if full.suffix.lower() in (".md", ".markdown") and full.is_file():
                    docs[doc] = document(parser, full.read_text(encoding="utf-8", errors="replace"))
            lines = violations(docs, paths)
        count = 0
        for count, line in enumerate(lines, 1):
            if args.check_file is None or count <= _WRITE_MAX_DIAGNOSTICS:
                if args.check_file is not None and len(line) > _WRITE_MAX_LINE_CHARS:
                    line = line[:_WRITE_MAX_LINE_CHARS] + "…"
                print(line)
        if args.check_file is not None and count > _WRITE_MAX_DIAGNOSTICS:
            print(f"… {count - _WRITE_MAX_DIAGNOSTICS} additional violations not shown")
        if count:
            return 1
        if args.check_file is None:
            print("doc links: OK")
        return 0
    except (ImportError, OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"doc links: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
