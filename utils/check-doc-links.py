#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Check that every relative link in a tracked Markdown file resolves to a repository path.

A link to a path the repository does not have is a false claim to every reader, agents
included. Checked: inline links and images, reference definitions, HTML href/src. A
repository-root /path link resolves against the repository root, as GitHub renders it.
Skipped: absolute URLs, protocol-relative //host URLs, pure
#anchors, and anything inside a code span or fenced code block. A
target resolves when it is a tracked or untracked-but-not-ignored file, or a directory
holding one; build outputs do not count. KNOWN_BROKEN lists the links that were already
broken when this check was added; an entry that no longer matches a broken link is
reported too, so the list only shrinks. Every run first checks a planted-violation
fixture and exits 2 if the checker no longer reports exactly the planted links. A file
whose code fences do not balance is reported as a violation, because lines past an
unclosed fence cannot be checked.

Exit codes: 0 clean, 1 violations, 2 environment error or self-test failure.
"""

import argparse
import bisect
import html.entities
import os
import posixpath
import re
import subprocess
import sys
from urllib.parse import unquote

# (document, link target as written): remove an entry when its link is fixed.
KNOWN_BROKEN = {
    ("test-validation/README.md", "../test-apps/README.md"),
    ("test-validation/README.md", "./.gitlab/dd-trace-integration/.gitlab-ci.yml"),
}

_REF_DEF = re.compile(r"^ {0,3}\[[^\]]+\]:\s*(?:<([^>]*)>|(\S+))")
_HTML = re.compile(r"""(?:href|src)\s*=\s*["']([^"']+)["']""")
# unquoted attribute values are valid HTML: scan tags attribute by attribute so a quoted
# value that merely mentions src=... is not read as an attribute of its own
_HTML_TAG = re.compile(r"<[A-Za-z][^<>]*>")
_HTML_ATTR = re.compile(r"""\s([^\s"'<>/=]+)(?:\s*=\s*(?:"[^"]*"|'[^']*'|([^\s"'=<>`]+)))?""")
# a block ends at a blank line, a fence, or a line that opens a new block (heading, list
# item, quote, thematic break, table row); links are parsed across the lines of one block
_BLOCK_START = re.compile(r"^ {0,3}(?:#{1,6}(?:[ \t]|$)|[-*+](?:[ \t]|$)|\d{1,9}[.)](?:[ \t]|$)|>|(?:[-*_][ \t]*){3,}$|\|)")
# a link may span at most this many lines: the scan of an unterminated destination runs
# to the end of the block, so an unbounded block would make a run of `[a](((` quadratic
_BLOCK_MAX_LINES = 16
_FENCE = re.compile(r"^ {0,3}(```+|~~~+)")
_SCHEME = re.compile(r"^[a-zA-Z][a-zA-Z0-9+.\-]*:")
_CHAR_REF = re.compile(r"&(#[0-9]{1,7}|#[xX][0-9a-fA-F]{1,6}|[a-zA-Z][a-zA-Z0-9]*);")
# the full HTML5 named-reference table (semicolon forms only: CommonMark requires the
# terminating semicolon, so legacy semicolon-less references stay literal)
_NAMED_REFS = {k: v for k, v in html.entities.html5.items() if k.endswith(";")}


_ESCAPABLE = re.compile(r"[!-/:-@\[-`{-~]")


def _code_spans(line):
    """(start, end) of every code span, CommonMark rules: a backslash-escaped backtick
    is literal text and opens no span, while inside a span the backslash is literal, so
    the next backtick run of the opening length closes it whatever precedes it. Same-
    length closes keep the old regex's semantics (a longer run is never a closer, and a
    sub-run of it never opens); offsets are over the raw line, so span-aware label and
    HTML scanning sees exactly the source."""
    spans = []
    i, n = 0, len(line)
    while i < n:
        if line[i] == "\\" and i + 1 < n and _ESCAPABLE.match(line[i + 1]):
            i += 2
            continue
        if line[i] != "`":
            i += 1
            continue
        j = i
        while j < n and line[j] == "`":
            j += 1
        delim = line[i:j]
        k = j
        while True:
            k = line.find(delim, k)
            if k < 0:
                i = j  # unclosed run: literal text, no span
                break
            if (k > 0 and line[k - 1] == "`") or (k + len(delim) < n and line[k + len(delim)] == "`"):
                e = k + len(delim)  # the hit sits inside a longer run: not a same-length
                while e < n and line[e] == "`":  # closer; skip the whole run at once, or
                    e += 1  # a backtick-heavy line retries find() per character
                k = e
                continue
            spans.append((i, k + len(delim)))
            i = k + len(delim)
            break
    return spans


def targets(text):
    """(line number, link text, raw target) for every link outside code; split on \\n
    only so line numbers match grep and editors. The text is quoted in diagnostics so
    a rejection names the offending line, not just the target. Link text may nest one
    level of brackets and the destination may hold balanced parentheses (CommonMark).
    Inline links are parsed across the lines of one block (a run of non-blank lines
    that no heading, list item, quote, rule, table row or fence interrupts), so a
    wrapped label or a destination on the next line is checked; the diagnostic names
    the line the link opens on. A fence closes only on
    a bare marker line of the same character and at least the opening length
    (CommonMark forbids an info string on a closing fence); lines past an unclosed
    fence are skipped and reported by unbalanced()."""
    fence = None  # (char, opening length, opening line number)
    block = []  # (line number, line) of the open block
    for lineno, line in enumerate(text.split("\n"), 1):
        m = _FENCE.match(line)
        if m:
            yield from _block_targets(block)
            block = []
            ch, size = m.group(1)[0], len(m.group(1))
            if fence is None:
                fence = (ch, size, lineno)
            elif ch == fence[0] and size >= fence[1] and not line[m.end():].strip():
                fence = None
            continue
        if fence is not None:
            continue
        if not line.strip() or _BLOCK_START.match(line) or len(block) >= _BLOCK_MAX_LINES:
            yield from _block_targets(block)
            block = []
        if line.strip():
            block.append((lineno, line))
    yield from _block_targets(block)


def _block_targets(block):
    """targets() for one block of (line number, line) pairs."""
    if not block:
        return
    starts, off = [], 0
    for _, line in block:
        starts.append(off)
        off += len(line) + 1
    body = "\n".join(line for _, line in block)
    # an escaped backtick is literal punctuation (CommonMark) and opens no span, but
    # a backslash inside a span is literal too: there the backtick closes the span
    # regardless of a preceding backslash, so only openers honor escapes
    spans = _code_spans(body)
    found = [(block[bisect.bisect_right(starts, pos) - 1][0], label, raw)
             for pos, label, raw in _inline_links(body, spans)]
    for (lineno, line), start in zip(block, starts):
        m = _REF_DEF.match(line)
        if m and not _in_spans(start + m.start(), spans):
            # `<>` is a valid empty reference destination: `or` would collapse it
            # to None and crash resolve()
            raw = m.group(1) if m.group(1) is not None else m.group(2)
            found.append((lineno, "[%s]" % m.group(0)[1:m.group(0).find("]")], raw))
        for m in _HTML.finditer(line):
            if not _in_spans(start + m.start(), spans):
                found.append((lineno, m.group(0), m.group(1)))
        for tag in _HTML_TAG.finditer(line):
            if _in_spans(start + tag.start(), spans):
                continue
            for attr in _HTML_ATTR.finditer(tag.group(0)):
                if attr.group(2) is not None and attr.group(1).lower() in ("href", "src"):
                    found.append((lineno, "%s=%s" % (attr.group(1), attr.group(2)), attr.group(2)))
    # stable: per line, inline links first, then the reference definition, then HTML
    found.sort(key=lambda t: t[0])
    yield from found


def _in_spans(i, spans):
    """True when offset i falls inside a code span of the line."""
    return any(a <= i < b for a, b in spans)


def _bracket_matches(line, spans):
    """{index of [: index of its matching ]} with escaped brackets literal and code spans
    atomic (a bracket inside one neither opens nor closes); unmatched brackets are
    absent."""
    out, stack = {}, []
    i, n, sp = 0, len(line), 0
    while i < n:
        while sp < len(spans) and spans[sp][1] <= i:
            sp += 1
        if sp < len(spans) and spans[sp][0] <= i:
            i = spans[sp][1]
            continue
        c = line[i]
        if c == "\\":
            i += 2
            continue
        if c == "[":
            stack.append(i)
        elif c == "]" and stack:
            out[stack.pop()] = i
        i += 1
    return out


def _inline_links(line, spans=(), depth=0):
    """(offset of the opening bracket, link text, raw destination) for [text](dest) and
    ![alt](dest), with balanced brackets in the text and a destination parsed with full
    parenthesis nesting ([x](doc((1)).md) names doc((1)).md, not doc). Escaped brackets
    are literal. `line` may span several lines of one block: a line ending is whitespace
    around the destination and title, and the text may wrap. A link nested in a label
    reports the offset of the outermost opening bracket."""
    i, n = 0, len(line)
    match = _bracket_matches(line, spans)
    while i < n:
        if line[i] == "\\":
            i += 2
            continue
        if line[i] != "[":
            i += 1
            continue
        span_end = next((b for a, b in spans if a <= i < b), None)
        if span_end is not None:
            i = span_end  # a code span is atomic: no link starts or ends inside it
            continue
        # the matching bracket comes from one precomputed pass, so an unclosed [ costs
        # nothing and a block of them stays linear
        close = match.get(i)
        j = close + 1 if close is not None else n
        if close is None or j >= n or line[j] != "(":
            # not a link: the bracket contents are ordinary text and are re-parsed
            # (a link nested in prose brackets is still a link); an unclosed one
            # re-parses the same way (CommonMark)
            i = i + 1
            continue
        k = j + 1
        while k < n and line[k] in " \t\n":
            k += 1
        if k < n and line[k] in "\"'":
            i = i + 1  # a destination cannot start with a quote; re-parse the contents
            continue
        if k < n and line[k] == "<":
            end = line.find(">", k + 1)
            if end == -1 or "\n" in line[k + 1:end]:  # a <destination> holds no line ending
                i = i + 1
                continue
            label = line[i + 1:j - 1]
            yield i, label, line[k + 1:end]
            if depth < 16:  # an image nested in a link label is itself a link
                inner = [(a - i - 1, b - i - 1) for a, b in spans if a >= i + 1 and b <= j - 1]
                yield from ((i, lb, rw) for _, lb, rw in _inline_links(label, inner, depth + 1))
            i = end + 1
            continue
        paren, k2 = 1, k
        while k2 < n:
            c = line[k2]
            if c == "\\":
                k2 += 1
            elif c == "(":
                paren += 1
            elif c == ")":
                paren -= 1
                if paren == 0:
                    break
            elif c.isspace() and paren == 1:
                break  # whitespace ends the destination; a title may follow
            k2 += 1
        if paren != 0:
            # whitespace ended the destination at depth 1: a quoted title follows
            # (parentheses inside the quotes are literal), up to the ")" that closes
            # the link's own opening parenthesis
            k3 = k2
            while k3 < n and line[k3] in " \t\n":
                k3 += 1
            if k3 < n and line[k3] in "\"'":
                q = line[k3]
                k3 += 1
                while k3 < n and line[k3] != q:
                    k3 += 1 if line[k3] != "\\" else 2
                if k3 >= n or line[k3] != q:
                    i = i + 1  # unterminated title: CommonMark re-parses the contents
                    continue
                k3 += 1
            elif k3 < n and line[k3] == "(":
                # parenthesized title: balanced parentheses, escapes included
                pd = 1
                k3 += 1
                while k3 < n and pd:
                    if line[k3] == "\\":
                        k3 += 1
                    elif line[k3] == "(":
                        pd += 1
                    elif line[k3] == ")":
                        pd -= 1
                    k3 += 1
                if pd:
                    i = i + 1  # unterminated title: CommonMark re-parses the contents
                    continue
            while k3 < n and line[k3] in " \t\n":
                k3 += 1
            if k3 >= n or line[k3] != ")":
                i = i + 1  # garbage after the title: not a link, re-parse as text
                continue
            label = line[i + 1:j - 1]
            yield i, label, line[k:k2]
            if depth < 16:
                inner = [(a - i - 1, b - i - 1) for a, b in spans if a >= i + 1 and b <= j - 1]
                yield from ((i, lb, rw) for _, lb, rw in _inline_links(label, inner, depth + 1))
            i = k3 + 1
            continue
        label = line[i + 1:j - 1]
        yield i, label, line[k:k2]
        if depth < 16:
            inner = [(a - i - 1, b - i - 1) for a, b in spans if a >= i + 1 and b <= j - 1]
            yield from ((i, lb, rw) for _, lb, rw in _inline_links(label, inner, depth + 1))
        i = k2 + 1


def unbalanced(text):
    """Line number of a code fence that is never closed, or None. A file with one is
    only checked down to that line, so it must be reported, never silently skipped."""
    fence = None
    for lineno, line in enumerate(text.split("\n"), 1):
        m = _FENCE.match(line)
        if m:
            ch, size = m.group(1)[0], len(m.group(1))
            if fence is None:
                fence = (ch, size, lineno)
            elif ch == fence[0] and size >= fence[1] and not line[m.end():].strip():
                fence = None
    return fence[2] if fence else None


def resolve(doc, raw):
    """Repo-relative path the link names, or None when it is not a repository-relative
    link. A protocol-relative //host/path URL names a site and is skipped rather than
    guessed at; a /path link resolves against the repository root, as GitHub renders
    it. Fragments and queries split before percent-decoding:
    README.md%23x.md names the file README.md#x.md, not a fragment of README.md."""
    raw = raw.strip()
    # the fragment/query split happens only at unescaped delimiters, and CommonMark
    # unescapes backslash-escaped punctuation before the lookup: README\#x.md names
    # the file README#x.md, and note\(1\).md names note(1).md. Character references
    # decode first: a raw # inside &#46; is entity syntax, not a fragment delimiter,
    # and a decoded &#35; (rendering as #) does start a fragment (CommonMark hrefs)
    decoded = _decode_char_refs(raw)
    # the scheme check sees the entity-decoded destination (https&colon;// is a scheme)
    # but not the percent-decoded one: %3a never introduces a scheme (URL resolution)
    if _SCHEME.match(decoded):
        return None
    target = re.split(r"(?<!\\)[#?]", decoded, maxsplit=1)[0]
    target = unquote(re.sub(r"\\([!-/:-@\[-`{-~])", r"\1", target))
    if not target or target.startswith("//"):
        return None
    if target.startswith("/"):
        return posixpath.normpath(target[1:] or ".")
    return posixpath.normpath(posixpath.join(posixpath.dirname(doc), target))


def _decode_char_refs(text):
    """CommonMark-decoded character references; unknown entities (&nope;) stay literal,
    so their raw # still splits. Numeric refs map 0 and out-of-range/surrogate values to
    U+FFFD, matching the spec's replacement behavior."""
    def sub(m):
        body = m.group(1)
        if body.startswith("#"):
            cp = int(body[2:], 16) if body[1] in "xX" else int(body[1:])
            if cp == 0 or 0xD800 <= cp <= 0xDFFF or cp > 0x10FFFF:
                return "\ufffd"
            return chr(cp)
        return _NAMED_REFS.get(body + ";", m.group(0))
    return _CHAR_REF.sub(sub, text)


def broken_links(docs, paths):
    """(doc, line, link text, raw target) for each link in docs ({path: text}) that
    names neither a path in `paths` nor a directory holding one."""
    dirs = set()
    for p in paths:
        while p:
            parent = posixpath.dirname(p)
            nxt = posixpath.normpath(parent) if parent else "."
            dirs.add(nxt)
            # dirname stops shrinking only at "/": without the break an absolute path
            # in paths (the CLI accepts one for --check-file) spins here forever
            if nxt == "." or nxt == p:
                break
            p = nxt
    out = []
    for doc in sorted(docs):
        for lineno, label, raw in targets(docs[doc]):
            rel = resolve(doc, raw)
            if rel is not None and rel not in paths and rel not in dirs:
                out.append((doc, lineno, label, raw))
    return out


def _listed_paths(root, cands):
    """Repo paths under the literal candidate pathspecs: tracked, or untracked and not
    ignored — the same universe the full `git ls-files --cached --others
    --exclude-standard` enumeration returns, restricted to the candidate paths. Raises
    on a git failure."""
    # a path longer than PATH_MAX names no filesystem object and would overflow a
    # single argv entry: leave it unqueried, so the link reports broken
    cands = {c for c in cands if len(c) <= 4096}
    if not cands:
        return set()
    if len(cands) <= 128:
        # pathspec-restricted queries keep the untracked walk narrow for the common
        # one-document case
        argv = ["git", "-C", root, "ls-files", "-z", "--cached", "--others",
                "--exclude-standard", "--"] + [":(literal)" + c for c in sorted(cands)]
        res = subprocess.run(argv, stdout=subprocess.PIPE, check=True)
        listed = {p.decode("utf-8", "surrogateescape") for p in res.stdout.split(b"\0") if p}
        # git lists files deleted from the worktree but still in the index; they are
        # not link targets and must not seed directory resolution
        return {p for p in listed if os.path.exists(os.path.join(root, p))}
    # a link farm can name thousands of targets: one full enumeration plus an
    # intersection beats a process spawn per chunk on the per-write hot path
    argv = ["git", "-C", root, "ls-files", "-z", "--cached", "--others", "--exclude-standard"]
    res = subprocess.run(argv, stdout=subprocess.PIPE, check=True)
    listed = {p.decode("utf-8", "surrogateescape") for p in res.stdout.split(b"\0") if p}
    # same worktree-deleted filter as the pathspec branch, before directory derivation
    listed = {p for p in listed if os.path.exists(os.path.join(root, p))}
    out = listed & set(cands)
    # ls-files lists files, never directories: a directory target resolves when some
    # listed file sits under it, so [x](doc/architecture) works in large documents
    # while git-ignored build outputs (no listed files inside) stay unresolved
    dirs = set()
    for p in listed:
        parent = posixpath.dirname(p)
        while parent and parent != ".":
            dirs.add(parent)
            parent = posixpath.dirname(parent)
    out |= cands & dirs
    return out


def report(broken, known, include_stale=True):
    """Violation lines: broken links not in `known`, and (unless include_stale is false)
    `known` entries no longer broken. Each line quotes the link text so the rejection
    names the offending line."""
    seen = {(doc, raw) for doc, _, _, raw in broken}
    lines = []
    exempted = set()
    for doc, n, label, raw in broken:
        if (doc, raw) in known:
            # one occurrence per KNOWN_BROKEN entry is grandfathered; a second broken
            # link to the same target is new breakage
            if (doc, raw) in exempted:
                lines.append("%s:%d: broken link %r (link text %r) (no such path in the "
                             "repository; KNOWN_BROKEN exempts one occurrence)" % (doc, n, raw, label))
            else:
                exempted.add((doc, raw))
        else:
            lines.append("%s:%d: broken link %r (link text %r) (no such path in the repository)"
                         % (doc, n, raw, label))
    if include_stale:
        lines += ["%s: KNOWN_BROKEN entry %r is no longer broken; remove it" % entry
                  for entry in sorted(known - seen)]
    return lines


def self_test():
    docs = {
        "doc/A.md": "\n".join([
            "[ok](B.md) [dir](sub) [root](..) [anchor](#x) [web](https://example.com/y.md) [cdn](//cdn.example.com/i.png) [abs](/doc/README.md)",
            "[bad](Missing.md)",                        # EXPECT line 2
            "[outer [inner] text](Missing2.md)",        # EXPECT line 3: nested text brackets
            "`[code](Nope.md)`",
            "```",
            "[fenced](Nope.md)",
            "```",
            '<img src="../img/gone.png"> [frag](B.md#sec) [diff](D(2).md) ![lost](../img/lost.png)',  # EXPECT src, lost
            "[ref]: ../top.md",
            "[known](Old.md) [deep](../deep/x) [gone2](absent(2).md)",  # EXPECT absent(2).md
            "``[spanskip](Nope2.md)`` [spanbad](Missing3.md) [deep2](doc((1)).md)",  # EXPECT Missing3, doc((1)).md
            "[enc](missing%23x.md)",                    # EXPECT missing%23x.md (decoded to missing#x.md)
            '[titled](Missing4.md "the title") [t2](B.md "t") [esc]\\[skip](Nope4.md)\\]',  # EXPECT Missing4
            '[unterm](Missing5.md "open [real](Missing6.md)',  # EXPECT Missing6: the unclosed construct is text
            '[unclosed [real2](Missing7.md)',  # EXPECT Missing7: an unclosed bracket is text
            '[bracketed [link](Missing8.md) text]',  # EXPECT Missing8: a link inside prose brackets
            '[x]( "[nested](Missing10.md)")',  # EXPECT Missing10: a quoted destination is not a destination
            '[outer](B.md "unfinished [inner](Missing11.md "t")',  # EXPECT Missing11: the mis-quoted title is text
            '[ref]: <>',  # EXPECT none: an empty reference destination is valid
            "[t1](Missing9.md 'f((') [t2](B.md \"f((\")",  # EXPECT Missing9: quoted titles hide their parens
            "[ref2]:MissingRef.md",  # EXPECT MissingRef: no whitespace needed after the colon
            "[pt](MissingPT.md (the title)) [pt2](B.md (ok))",  # EXPECT MissingPT: parenthesized title
            "[ptbad](B.md (open)",  # EXPECT none: unterminated title re-parses as text
            "[img](B.md)",  # resolvable
            "[![inner](MissingImg.md)](B.md)",  # EXPECT MissingImg: an image inside a link label
            "[escd](Missing\\(12\\).md)",  # EXPECT none: decoded to Missing(12).md, which exists
            "[escd2](Absent\\(3\\).md)",  # EXPECT Absent(3).md: escapes decoded before the lookup
            "[known](Old.md) again",  # EXPECT exempt-once message: KNOWN_BROKEN covers one occurrence
            "[Closing `]` token](MissingTok.md)",  # EXPECT MissingTok: a bracket inside a code span is not a label delimiter
            "[![![![![![x](Missing12.md)](B.md)](B.md)](B.md)](B.md)](B.md)",  # EXPECT Missing12: nesting beyond the old cap
            "[ent](README&#46;md) [fragEnt](B.md&#35;sec) [named](B&period;md)",  # EXPECT none: &#46; decodes to ., decoded &#35; splits as a fragment, &period; is in the HTML5 table
            "[litent](No&#pe;.md)",  # EXPECT No&: an unknown entity stays literal, its raw # splits
            "\\`[gone](MissingEB.md)\\` [after](MissingEB2.md)",  # EXPECT MissingEB, MissingEB2: escaped backticks are not code delimiters
            "`code \\`[inside](MissingCS.md)` [out](MissingCS2.md)",  # EXPECT MissingCS, MissingCS2: inside a span the backslash is literal, so the escaped-looking backtick closes it and both links are live
            "[url](https&colon;//example.com/x)",  # EXPECT none: &colon; decodes to : and the destination is a scheme URL
        ]),
        "doc/B.md": "",
        "doc/Missing(12).md": "",
        # blocks: each case below shares one paragraph with the next, so the separating
        # lines are chosen to end or continue it
        "doc/C.md": "\n".join([
            '<img src=MissingU.png> <a title="see src=NotAttr.md" href=B.md>',  # EXPECT MissingU: an unquoted attribute value; the quoted title is not an attribute
            "[rootbad](/doc/MissingRoot.md) [rootok](/doc/README.md) [cdn2](//cdn.example.com/x.js)",  # EXPECT MissingRoot: /path resolves from the repository root
            "[wrapped label",
            "continues](MissingML1.md)",  # EXPECT MissingML1 (reported at line 3): the label wraps
            "[dest](",
            "MissingML2.md)",  # EXPECT MissingML2 (line 5): the destination starts on the next line
            "[dest2](MissingML3.md",
            ")",  # EXPECT MissingML3 (line 7): the closing parenthesis is on the next line
            "[dest3](MissingML4.md",
            '"title")',  # EXPECT MissingML4 (line 9): the title is on the next line
            "[dest4](B.md",
            '"title") [ok](',
            "B.md)",  # EXPECT none: resolvable across lines
            "- item [open",
            "- next](MissingBlk.md)",  # EXPECT none: a list item ends the block, so no link spans it
            "[brk](",
            "",
            "MissingBlank.md)",  # EXPECT none: a blank line ends the block
        ]),
    }
    paths = {"doc/A.md", "doc/B.md", "doc/sub/C.md", "top.md", "deep/x/y/Z.md", "doc/D(2).md",
             "doc/README.md",
             "doc/Missing(12).md"}
    known = {("doc/A.md", "Old.md"), ("doc/A.md", "Fixed.md")}
    got = report(broken_links(docs, paths), known)
    want = ["doc/A.md:2: broken link 'Missing.md' (link text 'bad') (no such path in the repository)",
            "doc/A.md:3: broken link 'Missing2.md' (link text 'outer [inner] text') (no such path in the repository)",
            "doc/A.md:8: broken link '../img/lost.png' (link text 'lost') (no such path in the repository)",
            "doc/A.md:8: broken link '../img/gone.png' (link text 'src=\"../img/gone.png\"') (no such path in the repository)",
            "doc/A.md:10: broken link 'absent(2).md' (link text 'gone2') (no such path in the repository)",
            "doc/A.md:11: broken link 'Missing3.md' (link text 'spanbad') (no such path in the repository)",
            "doc/A.md:11: broken link 'doc((1)).md' (link text 'deep2') (no such path in the repository)",
            "doc/A.md:12: broken link 'missing%23x.md' (link text 'enc') (no such path in the repository)",
            "doc/A.md:13: broken link 'Missing4.md' (link text 'titled') (no such path in the repository)",
            "doc/A.md:14: broken link 'Missing6.md' (link text 'real') (no such path in the repository)",
            "doc/A.md:15: broken link 'Missing7.md' (link text 'real2') (no such path in the repository)",
            "doc/A.md:16: broken link 'Missing8.md' (link text 'link') (no such path in the repository)",
            "doc/A.md:17: broken link 'Missing10.md' (link text 'nested') (no such path in the repository)",
            "doc/A.md:18: broken link 'Missing11.md' (link text 'inner') (no such path in the repository)",
            "doc/A.md:20: broken link 'Missing9.md' (link text 't1') (no such path in the repository)",
            "doc/A.md:21: broken link 'MissingRef.md' (link text '[ref2]') (no such path in the repository)",
            "doc/A.md:22: broken link 'MissingPT.md' (link text 'pt') (no such path in the repository)",
            "doc/A.md:25: broken link 'MissingImg.md' (link text 'inner') (no such path in the repository)",
            "doc/A.md:27: broken link 'Absent\\\\(3\\\\).md' (link text 'escd2') (no such path in the repository)",
            "doc/A.md:28: broken link 'Old.md' (link text 'known') (no such path in the repository; KNOWN_BROKEN exempts one occurrence)",
            "doc/A.md:29: broken link 'MissingTok.md' (link text 'Closing `]` token') (no such path in the repository)",
            "doc/A.md:30: broken link 'Missing12.md' (link text 'x') (no such path in the repository)",
            "doc/A.md:32: broken link 'No&#pe;.md' (link text 'litent') (no such path in the repository)",
            "doc/A.md:33: broken link 'MissingEB.md' (link text 'gone') (no such path in the repository)",
            "doc/A.md:33: broken link 'MissingEB2.md' (link text 'after') (no such path in the repository)",
            "doc/A.md:34: broken link 'MissingCS.md' (link text 'inside') (no such path in the repository)",
            "doc/A.md:34: broken link 'MissingCS2.md' (link text 'out') (no such path in the repository)",
            "doc/C.md:1: broken link 'MissingU.png' (link text 'src=MissingU.png') (no such path in the repository)",
            "doc/C.md:2: broken link '/doc/MissingRoot.md' (link text 'rootbad') (no such path in the repository)",
            "doc/C.md:3: broken link 'MissingML1.md' (link text 'wrapped label\\ncontinues') (no such path in the repository)",
            "doc/C.md:5: broken link 'MissingML2.md' (link text 'dest') (no such path in the repository)",
            "doc/C.md:7: broken link 'MissingML3.md' (link text 'dest2') (no such path in the repository)",
            "doc/C.md:9: broken link 'MissingML4.md' (link text 'dest3') (no such path in the repository)",
            "doc/A.md: KNOWN_BROKEN entry 'Fixed.md' is no longer broken; remove it"]
    if got != want:
        return False, got
    # A fence line with an info string opens a fence; it never closes one (CommonMark).
    # An unclosed fence must silence the rest of the file and must be detectable.
    tricky = """```bash
[skipped](Nope.md) inside the bash fence
   ```bash
[skipped](Nope.md) inside the nested fence
```
[reported](Nope.md)
"""
    if [t[1:] for t in targets(tricky)] != [("reported", "Nope.md")]:
        return False, ["info-string fence must not close"]
    if unbalanced(tricky) is not None:
        return False, ["balanced tricky text reported unbalanced"]
    dangling = "```bash\n[skipped](Nope.md)\n"
    if unbalanced(dangling) != 1 or list(targets(dangling)):
        return False, ["unclosed fence must silence and be reported"]
    return True, want


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--root", default=None,
                    help="repository root (default: the checkout containing this script; "
                         "required when the script runs from stdin)")
    ap.add_argument("--check-file", metavar="DOC",
                    help="check markdown content from stdin as repo-relative doc DOC against "
                         "the repository's current paths; exit 1 on violations (used by the "
                         "doc-links write guards)")
    args = ap.parse_args(argv)
    if args.check_file is not None:
        args.check_file = posixpath.normpath(args.check_file)
    if args.root is not None:
        root = args.root
    else:
        try:
            # the file-based default; "__file__" is absent under `python3 -`
            root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        except NameError:
            print("doc links: --root is required when the checker runs from stdin",
                  file=sys.stderr)
            return 2

    ok, got = self_test()
    if not ok:
        print("doc links: self-test FAILED, checker drift; got:\n  " + "\n  ".join(got))
        return 2
    if args.check_file is not None:
        # A single incoming write: skip stale-KNOWN_BROKEN reporting, or fixing one of
        # those links in a rewritten file would be blocked as a violation.
        content = sys.stdin.read()
        # resolve() and the directory derivation in broken_links() are repo-relative:
        # the CLI accepts an absolute --check-file (the guards never pass one), which
        # must not seed absolute ancestors into paths
        doc = args.check_file
        if os.path.isabs(doc):
            doc = os.path.relpath(doc, root)
        docs = {doc: content}
        # Only the targets this document names need resolving: query git for exactly
        # those pathspecs instead of enumerating the whole repository, because the
        # write guards run this on every markdown write. A target outside the checkout
        # (leading "..") can never be in paths, so it is skipped and reported broken.
        cands = {resolve(doc, raw) for _, _, raw in targets(content)}
        cands.discard(None)
        inside = {c for c in cands if c not in {".", ".."} and not c.startswith("../")}
        paths = {doc}  # the incoming document exists prospectively
        if "." in cands:
            paths.add(".")  # the repository root itself always resolves
        try:
            if inside:
                paths |= _listed_paths(root, inside)  # worktree-deleted entries filtered inside
        except (OSError, subprocess.CalledProcessError) as exc:
            print("doc links: git ls-files failed: %s" % exc, file=sys.stderr)
            return 2
        lines = report(broken_links(docs, paths), KNOWN_BROKEN, include_stale=False)
        ln = unbalanced(content)
        if ln is not None:
            lines.append("%s:%d: unclosed code fence; lines after it are not checked"
                         % (args.check_file, ln))
        for line in lines:
            print(line)
        return 1 if lines else 0
    try:
        res = subprocess.run(["git", "-C", root, "ls-files", "-z", "--cached", "--others",
                              "--exclude-standard"], stdout=subprocess.PIPE, check=True)
    except (OSError, subprocess.CalledProcessError) as exc:
        print("doc links: git ls-files failed: %s" % exc, file=sys.stderr)
        return 2
    paths = {p.decode("utf-8", "surrogateescape") for p in res.stdout.split(b"\0") if p}
    # a worktree-deleted but still-indexed file is neither a document nor a target
    paths = {p for p in paths if os.path.exists(os.path.join(root, p))}
    docs = {}
    for doc in sorted(paths):
        full = os.path.join(root, doc)
        if doc.lower().endswith((".md", ".markdown")) and os.path.isfile(full):
            with open(full, encoding="utf-8", errors="replace") as fh:
                docs[doc] = fh.read()
    lines = report(broken_links(docs, paths), KNOWN_BROKEN)
    for doc in sorted(docs):
        ln = unbalanced(docs[doc])
        if ln is not None:
            lines.append("%s:%d: unclosed code fence; lines after it are not checked" % (doc, ln))
    for line in lines:
        print(line)
    if lines:
        return 1
    print("doc links: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
