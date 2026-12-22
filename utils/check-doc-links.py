#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Check repository-relative Markdown links and images with a CommonMark parser.

Also checks HTML href/src, unused reference definitions, and unclosed fences.
Markdown diagnostics identify the containing block's first line. Run
`python3 -I utils/install-guard-parsers.py --markdown-only` to install the parser.
Exit codes: 0 clean, 1 violations, 2 environment error or self-test failure,
3 unexpected checker failure.

Supported Markdown semantics (both check modes apply the same rules):
- CommonMark (commonmark preset plus tables) via the pinned markdown-it-py build.
- Image alt text is not scanned: a browser renders it as plain text, so a link
  inside alt text is not a link.
- Content of raw-text HTML elements (script, style, textarea, title, xmp, iframe,
  noembed, noframes, plaintext) is not scanned: browsers do not render it. HTML
  ignores a self-closing slash on a non-void element, so `<script/>` opens the
  raw-text body like `<script>` does.
- A link destination ending in `/` requires a directory target.
- HTML href/src attribute values are trimmed of surrounding ASCII whitespace
  before resolution, like a browser; spaces inside a target must be percent-encoded.
- A Markdown symlink is an alias of its target: each in-repository physical
  document is scanned once, anchored at its canonical path, and a symlink whose
  target leaves the checkout is not a source document. Two directory-symlink
  aliases of one target are both accepted spellings of its documents.
- The parser's block-nesting limit (20) bounds the parse; a document deep enough
  to exhaust it cannot be validated and fails the run instead of passing silently.
- Documents and diagnostics are UTF-8 on both stdin and stdout regardless of locale.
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
_MD_SUFFIXES = (".md", ".markdown")
_SCHEME = re.compile(r"^[a-zA-Z][a-zA-Z0-9+.\-]*:")
_HTML_WS = " \t\n\f\r"
# Elements whose content browsers never render as markup; links inside them are dead.
_RAW_TEXT_ELEMENTS = ("script", "style", "textarea", "title", "xmp", "iframe",
                      "noembed", "noframes", "plaintext")
_RAW_TEXT_CLOSE = re.compile(r"</([a-zA-Z][a-zA-Z0-9-]*)\s*>", re.ASCII)
# Stay below the adapters' subprocess output buffers even for multibyte diagnostics.
_WRITE_MAX_DIAGNOSTICS = 32
_WRITE_MAX_LINE_CHARS = 2048
# Well below every adapter timeout: a git call that outlives this deadline means the
# checker itself must fail (exit 2) rather than hold the editor write hostage.
_GIT_TIMEOUT = 10
_NESTING_LIMIT = 20
_NESTING_PROBE_LIMIT = 100_000
_EXPANSION_LIMIT = 100_000


def is_markdown_name(name):
    """The same end-of-name test the write guards apply, including a bare '.md' name."""
    return name.lower().endswith(_MD_SUFFIXES)


class ParseLimit(Exception):
    """The document exceeds the parser's block-nesting limit and cannot be validated."""


class AliasExpansionLimit(Exception):
    """Directory-symlink alias expansion exceeded its bounded size: the path set is
    incomplete and a verdict from it would silently misreport existing targets."""


def markdown_parser(max_nesting=_NESTING_LIMIT):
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
            # The fence rule retains the body in token.content; a closed fence also
            # consumes its closing line, so the consumed line count exceeds the body's.
            # A body at EOF keeps no trailing newline: count lines, not newlines.
            token = state.tokens[-1]
            body_lines = token.content.count("\n") + (0 if token.content.endswith("\n") or not token.content else 1)
            if body_lines == state.line - (start + 1):
                state.env.setdefault("unclosed_fences", []).append(start + 1)
        return matched

    md = MarkdownIt("commonmark", {"store_labels": True, "maxNesting": max_nesting}).enable("table")
    md.block.ruler.at("fence", check_fence, {"alt": ["paragraph", "reference", "blockquote", "list"]})
    return md


class HtmlLinks(HTMLParser):
    """Read attributes from HTML nodes without treating comments or code as markup.

    Raw-text element content is never markup for a browser; html.parser only applies
    CDATA mode to script and style, so the remaining raw-text elements are tracked here.
    The opening tag's own attributes are read before the raw-text mode starts: the rule
    suppresses the element's body, not its src or href.
    """

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.links = []
        self._raw = None

    def _read_attrs(self, tag, attrs):
        self.links.extend((self.getpos()[0], key, _trim_url(value)) for key, value in attrs
                          if key in ("href", "src") and value is not None)

    def handle_starttag(self, tag, attrs):
        # the opening tag's own src/href are read before raw-text mode starts, but
        # tag-like text inside the body of an open raw-text element never renders
        if self._raw:
            return
        self._read_attrs(tag, attrs)
        if tag in _RAW_TEXT_ELEMENTS:
            self._raw = tag

    def handle_startendtag(self, tag, attrs):
        if self._raw:
            return
        self._read_attrs(tag, attrs)
        # HTML ignores a self-closing slash on a non-void element: <script/> opens
        # the element and its body stays raw until a real close tag, exactly like
        # <script> (browsers, HTML5 tokenizer); html.parser skips its own CDATA
        # mode for startend tags, so the raw tracking here is the only one
        if tag in _RAW_TEXT_ELEMENTS:
            self._raw = tag

    def handle_endtag(self, tag):
        if self._raw == tag:
            self._raw = None


def _trim_url(value):
    """Browsers strip surrounding ASCII whitespace from URL attributes before resolving."""
    return value.strip(_HTML_WS)


def document(parser, text):
    """Return link destinations and unclosed-fence lines from one parse."""
    env = {}
    tokens = parser.parse(text, env)
    links = []
    line = 1
    raw = None
    # line spans where a raw-text element is open: visible markup (including
    # reference definitions) inside them never renders
    raw_spans = []
    for block in tokens:
        if block.map:
            line = block.map[0] + 1
        todo = [(block, line)]
        while todo:
            token, start = todo.pop()
            if raw:
                # markdown-it still tokenizes raw-text content as markup; the state
                # persists across blocks and tokens until the matching close tag.
                if token.type in ("html_inline", "html_block"):
                    close = _RAW_TEXT_CLOSE.search(token.content)
                    while close and close.group(1).lower() != raw:
                        close = _RAW_TEXT_CLOSE.search(token.content, close.end())
                    if close:
                        raw = None
                        raw_spans[-1][1] = start
                        # the close may carry rendered text after it, or open a new
                        # raw element: that remainder is visible markup, so scan it
                        rest = token.content[close.end():]
                        if rest.strip():
                            html = HtmlLinks()
                            html.feed(rest)
                            html.close()
                            if html._raw:
                                raw = html._raw
                                raw_spans.append([start, None])
                            links.extend((start + (offset - 1 if token.type == "html_block" else 0), key, value)
                                         for offset, key, value in html.links)
                todo.extend((child, start) for child in reversed(token.children or ()))
                continue
            if token.type in ("link_open", "image"):
                if "label" not in token.meta:
                    dest = token.attrGet("src" if token.type == "image" else "href")
                    if dest is not None:
                        links.append((start, token.type, dest))
                # Alt text renders as plain text: never descend into an image's
                # children, where markdown-it keeps the alt tokens. A reference-style
                # image's destination is checked through its reference definition.
                if token.type == "image":
                    continue
            if token.type in ("html_inline", "html_block"):
                # html.parser's CDATA mode only covers script/style; the other raw-text
                # elements keep their state across tokens of the same inline stream.
                html = HtmlLinks()
                html.feed(token.content)
                html.close()
                if html._raw:
                    raw = html._raw
                    raw_spans.append([start, None])
                links.extend((start + (offset - 1 if token.type == "html_block" else 0), key, value)
                             for offset, key, value in html.links)
            todo.extend((child, start) for child in reversed(token.children or ()))
    for span in raw_spans:
        if span[1] is None:
            span[1] = len(text.splitlines()) + 1
    # a reference definition inside a raw-text body never renders, so it is not a
    # destination the visible document can use
    links.extend((ref["map"][0] + 1, "reference definition", ref["href"])
                 for ref in [*env.get("references", {}).values(), *env.get("duplicate_refs", [])]
                 if not any(span[0] <= ref["map"][0] + 1 <= span[1] for span in raw_spans))
    return sorted(links, key=lambda link: link[0]), env.get("unclosed_fences", [])


def parse_document(parser, shadow, text, name):
    """Parse with the supported nesting limit and prove nothing was silently dropped.

    The block tokenizer stops (without an error) at the nesting limit, so a document
    deeper than the limit would yield a partial token stream and a clean verdict. The
    shadow parse with an effectively unbounded limit must agree; a disagreement, or a
    recursion limit from an extreme document, is a validation failure.
    """
    try:
        result = document(parser, text)
    except RecursionError as exc:
        raise ParseLimit(name) from exc
    try:
        if result != document(shadow, text):
            raise ParseLimit(name)
    except RecursionError as exc:
        raise ParseLimit(name) from exc
    return result


def resolve(doc, href):
    """Resolve a parsed href to (path, must_be_dir); URL syntax splits before decoding."""
    if _SCHEME.match(href) or href.startswith("//"):
        return None, False
    # A trailing slash on the PATH component names a directory: a fragment or query
    # after it does not. Normalize the slash away for candidate lookup but remember
    # the requirement so a regular-file target is still reported broken.
    path_part = re.split(r"[#?]", href, maxsplit=1)[0]
    must_be_dir = path_part.rstrip(_HTML_WS).endswith("/")
    path = unquote(path_part)
    if not path:
        return None, False
    if href.startswith("/"):
        return posixpath.normpath(path.lstrip("/") or "."), must_be_dir
    return posixpath.normpath(posixpath.join(posixpath.dirname(doc), path)), must_be_dir


def _through_dir_symlinks(root, path):
    """Rewrite a relative path through an on-disk directory symlink, or None.

    Git tracks a directory symlink as the link itself, so a pathspec naming a file
    under it matches nothing in ls-files output even though the document exists.
    The first symlinked component is resolved against the checkout; a target that
    leaves the checkout (or a dangling link) returns None so the destination stays
    reported missing.
    """
    current = root
    parts = path.split("/")
    for i, part in enumerate(parts):
        current = os.path.join(current, part)
        if not os.path.islink(current):
            continue
        target = os.path.realpath(current)
        root_real = os.path.realpath(root)
        if target != root_real and not target.startswith(root_real + os.sep):
            return None
        rest = "/".join(parts[i + 1:])
        resolved = os.path.join(target, rest) if rest else target
        rel = os.path.relpath(resolved, root_real).replace(os.sep, "/")
        if rel == ".." or rel.startswith("../") or os.path.isabs(rel):
            return None
        return posixpath.normpath(rel)
    return path


def _spec_ok(path):
    """Whether a relative path is a safe pathspec and ls-files member key."""
    return (path != "." and path != ".." and not path.startswith(("../", "/"))
            and "\0" not in path and len(os.fsencode(path)) <= 4096)


def listed_paths(root, candidates=None):
    """List actual checkout files; use a bounded pathspec query when practical."""
    # --literal-pathspecs pins the mode: an inherited GIT_LITERAL_PATHSPECS=1 would
    # otherwise turn the :(literal) prefixes into filename characters and report
    # every candidate as missing.
    argv = ["git", "--literal-pathspecs", "-C", root, "ls-files", "-z",
            "--cached", "--others", "--exclude-standard"]
    specs = []
    aliases = {}
    if candidates is not None:
        valid = [c for c in sorted(candidates) if _spec_ok(c)]
        if not valid:
            return set()
        # a candidate may reach its document through a tracked directory symlink:
        # query the resolved spelling too, then accept every original spelling when
        # the resolution exists in the checkout — two aliases can share one target,
        # and keeping only the first spelling would report the second broken. A
        # symlink to the checkout root resolves to '.', which no pathspec names:
        # it is kept as an alias key and admits the whole listing below.
        for c in valid:
            resolved = _through_dir_symlinks(root, c)
            if resolved is not None and resolved != c and (resolved == "." or _spec_ok(resolved)):
                aliases.setdefault(resolved, []).append(c)
        specs = valid + sorted(k for k in aliases if k != ".")
        # a root alias's descendants are the whole checkout: a pathspec query would
        # return only the symlink, so the unbounded listing feeds the expansion
        root_alias = "." in aliases
    try:
        if specs and not root_alias and len(specs) <= 128 and sum(len(os.fsencode(s)) + 1 for s in specs) < 32768:
            output = subprocess.check_output([*argv, "--", *specs], timeout=_GIT_TIMEOUT)
        else:
            output = subprocess.check_output(argv, timeout=_GIT_TIMEOUT)
    except OSError as exc:
        if exc.errno != errno.E2BIG:
            raise
        output = subprocess.check_output(argv, timeout=_GIT_TIMEOUT)
    listed = {os.fsdecode(p) for p in output.split(b"\0") if p}
    if candidates is not None:
        # The unbounded fallback lists the whole checkout; keep only the candidates
        # and their directory descendants so existence is not probed for unrelated
        # paths. The alias keys count as candidates: a resolved spelling being
        # listed is what admits the original spelling below. A root alias keeps the
        # whole listing: its descendants are what the expansion mirrors under it.
        alias_keys = frozenset(aliases)
        alias_prefixes = tuple(k + "/" for k in aliases)
        prefixes = tuple(c + "/" for c in candidates)
        keep_all = "." in aliases
        listed = {p for p in listed
                  if keep_all or p in candidates or p in alias_keys or p.startswith(prefixes)
                  or p.startswith(alias_prefixes)}
        for resolved, originals in aliases.items():
            if resolved == "." or resolved in listed:
                listed.update(originals)
            for other in [o for o in listed if o.startswith(resolved + "/")]:
                for original in originals:
                    listed.add(original + other[len(resolved):])
    expanded = set()
    dir_links = []
    for name in listed:
        full = os.path.join(root, name)
        if not os.path.exists(full):
            continue
        if os.path.isdir(full) and os.path.islink(full):
            dir_links.append((name, os.path.realpath(full)))
        else:
            expanded.add(name)
    # Git tracks a directory symlink as the link itself: documents under its target
    # are also reachable through the alias path, so the alias names must count as
    # existing or a link written through the alias is reported broken. Resolving
    # against realpath(root) keeps a link pointing out of the checkout from adding
    # names; symlinked FILES are already listed under their own name.
    root_real = os.path.realpath(root)
    # each round lets an alias see documents that only became reachable through an
    # earlier alias (stacked links); the round and size caps keep N aliases linear
    # instead of letting every alias re-expand every earlier alias's additions
    for _ in range(3):
        added = False
        for name, target in dir_links:
            if target != root_real and not target.startswith(root_real + os.sep):
                continue
            rel_target = os.path.relpath(target, root_real).replace(os.sep, "/")
            # a link to the checkout root resolves to '.': every document is under it
            prefix = "" if rel_target == "." else rel_target + "/"
            for other in list(expanded):
                if not other.startswith(prefix):
                    continue
                merged = f"{name}/{other[len(prefix):]}"
                if merged not in expanded:
                    if len(expanded) >= _EXPANSION_LIMIT:
                        raise AliasExpansionLimit(
                            f"directory-symlink alias expansion exceeded {_EXPANSION_LIMIT} paths; "
                            "the link check cannot complete for this checkout")
                    expanded.add(merged)
                    added = True
        if not added:
            break
    return expanded


def _source_eligible(root, doc):
    """Whether --check-file should check this document at all.

    Tracked files are source documents even when an ignore rule matches them; an
    untracked ignored path (including a prospective one) is scratch space, matching
    the repo-wide scan, which never lists it.
    """
    tracked = subprocess.run(["git", "--literal-pathspecs", "-C", root, "ls-files",
                              "--error-unmatch", "--", doc],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                             timeout=_GIT_TIMEOUT)
    if tracked.returncode == 0:
        return True
    # check-ignore takes pathnames, not pathspecs, and rejects pathspec magic:
    # keep literal mode off for it even when GIT_LITERAL_PATHSPECS is inherited
    env = {**os.environ, "GIT_LITERAL_PATHSPECS": "0"}
    ignored = subprocess.run(["git", "-C", root, "check-ignore", "-q", "--", doc],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                             env=env, timeout=_GIT_TIMEOUT)
    return ignored.returncode != 0


def _iter_documents(root, parser, shadow, paths):
    """Parse each eligible Markdown document once, anchored at its canonical path.

    A symlink is an alias: the physical document is scanned under its canonical name,
    and a symlink whose target leaves the checkout (or does not resolve) is not a
    source document — reading through it could otherwise pull content from anywhere.
    """
    root_real = Path(root).resolve()
    seen = set()
    for doc in sorted(paths):
        full = Path(root) / doc
        if not is_markdown_name(full.name):
            continue
        try:
            canonical = full.resolve()
            key = canonical.relative_to(root_real).as_posix()
        except (OSError, ValueError):
            continue  # unresolvable or escaping target: not an eligible document
        if key in seen or not canonical.is_file():
            continue
        # Eligibility is decided by the canonical document, the same document the
        # --check-file mode sees after the adapters canonicalize: a symlink alias
        # must not check a document the canonical name would skip.
        if not _source_eligible(str(root), key):
            continue
        seen.add(key)
        try:
            text = canonical.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        yield key, parse_document(parser, shadow, text, key)


def violations(documents, paths, include_stale=True):
    """Check files and listed directory ancestors, consuming each exception once."""
    dirs = {"."}
    for name in paths:
        parent = posixpath.dirname(name)
        while parent and parent not in dirs:
            dirs.add(parent)
            parent = posixpath.dirname(parent)
    exempted = set()
    for doc, (links, fences) in documents:
        for line, label, href in links:
            path, must_be_dir = resolve(doc, href)
            if path is None:
                continue
            if path in dirs or (not must_be_dir and path in paths):
                continue
            key = (doc, href)
            if key in KNOWN_BROKEN and key not in exempted:
                exempted.add(key)
                continue
            kind = "no such directory in the repository" if must_be_dir else "no such path in the repository"
            yield f"{doc}:{line}: broken link {href!r} ({label}, {kind})"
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
            and resolve("doc/A.md", "same%23file.md#fragment") == ("doc/same#file.md", False)
            and resolve("doc/A.md", "/README.md") == ("README.md", False)
            and resolve("doc/A.md", "//example.com/elsewhere") == (None, False)
            and resolve("doc/A.md", "sub/") == ("doc/sub", True)
            and resolve("doc/A.md", "guide/") == ("doc/guide", True))


def _relativize(doc, root):
    """A --check-file argument in native form, relative to root and POSIX-normalized."""
    doc = os.path.normpath(doc)
    if os.path.isabs(doc):
        doc = os.path.relpath(doc, root)
    doc = Path(doc).as_posix()
    return posixpath.normpath(doc)


def read_stdin_document():
    """The document bytes are UTF-8 by adapter contract, whatever the locale says."""
    data = sys.stdin.buffer.read()
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise ValueError(f"document is not valid UTF-8: {exc}") from exc


def main():
    # -I freezes locale-derived defaults; the document protocol is UTF-8 on both sides
    # regardless of the environment the checker runs under.
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", default=str(Path(__file__).resolve().parent.parent), help="checkout root")
    ap.add_argument("--check-file", metavar="DOC", help="check a proposed document on stdin")
    args = ap.parse_args()
    try:
        parser = markdown_parser()
        shadow = markdown_parser(max_nesting=_NESTING_PROBE_LIMIT)
        if not self_test(parser):
            print("doc links: self-test failed", file=sys.stderr)
            return 2
        if args.check_file is not None:
            doc = _relativize(args.check_file, args.root)
            if doc.startswith("../"):
                print(f"doc links: {args.check_file} is outside {args.root}", file=sys.stderr)
                return 2
            if not _source_eligible(args.root, doc):
                return 0  # untracked ignored scratch path: not a source document
            parsed = parse_document(parser, shadow, read_stdin_document(), doc)
            candidates = {p for _, _, href in parsed[0] if (p := resolve(doc, href)[0]) is not None}
            paths = listed_paths(args.root, candidates) | {doc}
            lines = violations([(doc, parsed)], paths, include_stale=False)
        else:
            paths = listed_paths(args.root)
            lines = violations(_iter_documents(args.root, parser, shadow, paths), paths)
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
    except ParseLimit as exc:
        print(f"doc links: {exc.args[0]}: exceeds the parser's block-nesting limit; "
              "the document cannot be validated", file=sys.stderr)
        return 2
    except AliasExpansionLimit as exc:
        print(f"doc links: {exc}", file=sys.stderr)
        return 2
    except (ImportError, OSError, ValueError, subprocess.CalledProcessError,
            subprocess.TimeoutExpired) as exc:
        print(f"doc links: {exc}", file=sys.stderr)
        return 2


def cli():
    """Boundary between the checker and its adapters: an unexpected exception must
    never masquerade as a violation verdict, so it gets its own status."""
    try:
        return main()
    except Exception as exc:  # noqa: BLE001 - the adapters' fail-open boundary
        print(f"doc links: unexpected checker failure: {exc!r}", file=sys.stderr)
        return 3


if __name__ == "__main__":
    sys.exit(cli())
