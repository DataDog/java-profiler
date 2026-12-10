#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Validate pull request description structure and human-review label agreement.

Checks every requirement from .agents/skills/pr-writing/SKILL.md that can be verified
mechanically:
  1. All five sections from .github/PULL_REQUEST_TEMPLATE.md are present and non-empty
     (after stripping HTML comments), with no leftover [JIRA-XXXX] placeholder outside a
     code fence and, when either security-review checklist line is present, at least one
     option ticked.
  2. Additional Notes declares an explicit Human review assessment (required/mandatory,
     recommended, or not needed/not required/none) with a reason.
  3. The PR's human_review:* labels agree with that assessment:
       required/mandatory -> human_review:mandatory
       recommended        -> human_review:recommended
       not needed/none    -> neither human_review:* label

Bot accounts (`PR_IS_BOT=true`, login ending in `[bot]`, or `app/<slug>` from `gh`)
and fork PRs (`PR_IS_FORK=true`) are exempt.
Reads PR_BODY, PR_LABELS (JSON array of strings), PR_AUTHOR, PR_IS_BOT and PR_IS_FORK
from the environment, so workflow expressions never reach a shell.

Exit codes: 0 valid or exempt, 1 violations or malformed PR_LABELS.
"""

import json
import os
import re
import sys

REQUIRED_SECTIONS = (
    ("what", "What does this PR do?"),
    ("motivation", "Motivation"),
    ("additional_notes", "Additional Notes"),
    ("how_to_test", "How to test the change?"),
    ("datadog_employees", "For Datadog employees"),
)

# Match bold template headings (`**Title**:` / `**Title:**` / `**Title**`) or markdown
# headings (`## Title`), optionally followed by inline content on the same line.
SECTION_PATTERNS = [
    (
        key,
        title,
        re.compile(
            r"^\s*(?:\*\*" + re.escape(title) + r":?\*\*\s*:?"
            r"|#{1,6}\s+" + re.escape(title) + r"\s*:?)(?:\s+(.*))?$",
            re.IGNORECASE,
        ),
    )
    for key, title in REQUIRED_SECTIONS
]

# A full fence delimiter run: the opener may carry an info string, the closer may not.
FENCE = re.compile(r"^\s*(`{3,}|~{3,})(.*)$")
EMPTY_LINE_NOISE = re.compile(r"^[\s\-*_:=#]*$")
# A template-shaped Jira line (`- [ ] JIRA: [JIRA-XXXX]`), the only form the placeholder
# scan flags: prose or inline code that merely mentions the placeholder stays valid.
JIRA_TEMPLATE_LINE = re.compile(r"\bJIRA:\s*\[?JIRA-XXXX", re.IGNORECASE)
SECURITY_SIGNING_ITEM = re.compile(
    r"^\s*-\s*\[([ xX])\]\s*If this PR touches code that signs or publishes",
    re.IGNORECASE | re.MULTILINE,
)
SECURITY_NONE_ITEM = re.compile(
    r"^\s*-\s*\[([ xX])\]\s*This PR doesn't touch any of that",
    re.IGNORECASE | re.MULTILINE,
)

# Line-level matcher after removing markdown bold/underline markers (`**`, `__`).
HUMAN_REVIEW_HEADER = re.compile(
    r"^\s*(?:[-*+]\s+)?human\s+review\b(?:\s*(?:assessment\s*)?[:—–-]|\s+is\b)\s*(.*)$",
    re.IGNORECASE,
)
LEVEL_RE = re.compile(
    r"^(?:`?(human_review:(?:mandatory|recommended))\b`?|"
    r"(required|mandatory|recommended|not\s+needed|not\s+required|none)\b)(.*)$",
    re.IGNORECASE,
)
# Parenthetical label echo, e.g. "(`human_review:recommended`)", does not count as a reason.
LABEL_ECHO = re.compile(
    r"\(\s*`?human_review:(?:mandatory|recommended)`?\s*\)", re.IGNORECASE
)
# An explicit human_review:<level> label mention anywhere in the assessment line also
# states the level (e.g. "a human reviewer must review this PR (label
# `human_review:mandatory\`)").
LABEL_ONLY = re.compile(r"human_review:(mandatory|recommended)\b", re.IGNORECASE)
REASON_CONTENT = re.compile(r"[A-Za-z0-9]")

HUMAN_REVIEW_LABELS = frozenset({"human_review:mandatory", "human_review:recommended"})
EXPECTED_LABELS = {
    "mandatory": frozenset({"human_review:mandatory"}),
    "recommended": frozenset({"human_review:recommended"}),
    "none": frozenset(),
}


def fence_delimiter(line, opener=""):
    """Return a valid opening or closing marker for the current fence state."""
    match = FENCE.match(line)
    if not match:
        return ""
    marker, info = match.groups()
    if opener:
        return marker if marker.startswith(opener) and not info.strip() else ""
    # CommonMark disallows backticks in a backtick fence's info string.
    return "" if marker[0] == "`" and "`" in info else marker


def _neutralize_code_markers(line):
    """Neutralize HTML comment markers inside inline code spans (same length, content
    otherwise literal): a literal <!-- in backticks must not open a comment that
    swallows the following sections, but everything else in a span (label mentions,
    placeholder examples) must stay visible to the label and placeholder scans.
    Per-line model: an unbalanced run stays as-is (its span would continue on the next
    line, which this scanner cannot see)."""
    out = list(line)
    i, n = 0, len(line)
    while i < n:
        if line[i] != "`":
            i += 1
            continue
        run = i
        while run < n and line[run] == "`":
            run += 1
        length = run - i
        close = line.find("`" * length, run)
        if close == -1:
            i = run
            continue
        seg = line[run:close]
        seg = seg.replace("<!--", "<!\x00\x00").replace("-->", "-\x00>")
        out[run:close] = list(seg)
        i = close + length
    return "".join(out)


def scan_fences_and_comments(text):
    """One pass over the raw lines tracking HTML comments and fences together: fence
    markers are inert inside a comment and comment syntax is inert inside a fence, so
    neither state can swallow the other's delimiter (a fenced example inside a comment
    must not leave an unclosed fence behind). Returns (stripped_lines, fenced_flags):
    comment text is removed outside fences, fenced lines are kept verbatim."""
    stripped, flags = [], []
    in_fence = False
    fence_char = ""
    in_comment = False
    for line in text.splitlines(keepends=True):
        if in_fence:
            if fence_delimiter(line, fence_char):
                in_fence = False
            stripped.append(line)
            flags.append(True)
            continue
        if in_comment:
            end = line.find("-->")
            if end == -1:
                stripped.append("")
                flags.append(False)
                continue
            line = line[end + 3:]
            in_comment = False
        marker = fence_delimiter(line)
        if marker:
            in_fence, fence_char = True, marker
            stripped.append(line)
            flags.append(True)
            continue
        line = _neutralize_code_markers(line)
        while True:
            start = line.find("<!--")
            if start == -1:
                break
            end = line.find("-->", start + 4)
            if end == -1:
                line = line[:start] + ("\n" if line.endswith("\n") else "")
                in_comment = True
                break
            line = line[:start] + line[end + 3:]
        stripped.append(line)
        flags.append(False)
    return stripped, flags


def parse_sections(body):
    """Return {section_key: [lines]} for each matched template section."""
    cleaned_lines, fenced = scan_fences_and_comments(body)
    sections = {}
    current = None
    for line, is_fenced in zip(cleaned_lines, fenced):
        if not is_fenced:
            matched = None
            for key, _title, pat in SECTION_PATTERNS:
                m = pat.match(line)
                if m:
                    matched = (key, m.group(1) or "")
                    break
            if matched is not None:
                current, inline = matched
                sections.setdefault(current, [])
                if inline.strip():
                    sections[current].append(inline)
                continue
        if current is not None:
            sections[current].append(line)
    return sections


def fence_flags(lines):
    """Per-line booleans: True when the line sits inside a fenced block (the opening
    fence line included). Both the assessment scan and the placeholder scan skip fenced
    lines: quoted template text is not an assessment or a placeholder. CommonMark
    closing rule: same fence character, at least the opener's length, no info string
    (and a backtick fence's info string cannot hold backticks)."""
    flags = []
    in_fence = False
    fence_char = ""
    for line in lines:
        marker = fence_delimiter(line, fence_char if in_fence else "")
        if marker:
            in_fence, fence_char = not in_fence, marker
        flags.append(in_fence)
    return flags


def has_content(lines):
    return any(not EMPTY_LINE_NOISE.fullmatch(line) for line in lines)


def normalize_level(label_token, word_token):
    if label_token:
        return "mandatory" if label_token.lower().endswith(":mandatory") else "recommended"
    word = re.sub(r"\s+", " ", word_token.lower())
    if word in ("required", "mandatory"):
        return "mandatory"
    if word == "recommended":
        return "recommended"
    return "none"


def parse_human_review(lines):
    """Parse Human review assessment(s) inside Additional Notes.

    Returns (level, errors) where level is 'mandatory', 'recommended', 'none', or None
    when missing/invalid/conflicting.
    """
    errors = []
    levels = []
    fenced = fence_flags(lines)
    for idx, raw in enumerate(lines):
        if fenced[idx]:
            continue
        plain = raw.replace("**", "").replace("__", "")
        m_hdr = HUMAN_REVIEW_HEADER.match(plain)
        if not m_hdr:
            continue
        rest = m_hdr.group(1).strip()
        m_lvl = LEVEL_RE.match(rest)
        if m_lvl:
            level = normalize_level(m_lvl.group(1), m_lvl.group(2))
            remainder = m_lvl.group(3)
        else:
            m_label = LABEL_ONLY.search(rest)
            if not m_label:
                errors.append(
                    "Human review assessment under Additional Notes must specify "
                    "required/mandatory, recommended, or not needed (got: %r)." % raw.strip()
                )
                continue
            level = "mandatory" if m_label.group(1).lower() == "mandatory" else "recommended"
            # The reason may surround the label mention ("...because it changes signal
            # handlers (label human_review:mandatory).") — keep both sides; the shared
            # cleanup below drops a parenthetical that merely echoes the label.
            remainder = rest[: m_label.start()] + rest[m_label.end() :]
        levels.append(level)
        # A second label mention naming a different level states two different review
        # levels ("Required (human_review:recommended)"); reject it instead of silently
        # trusting the first mention the parser saw.
        for m_echo in LABEL_ONLY.finditer(remainder):
            echo_level = "mandatory" if m_echo.group(1).lower() == "mandatory" \
                else "recommended"
            if echo_level != level:
                errors.append(
                    "Human review assessment under Additional Notes states two different "
                    "review levels (%s and %s)." % (level, echo_level)
                )
                break
        remainder = LABEL_ECHO.sub("", remainder)

        def _drop_empty_echo(m):
            # A parenthetical that holds no reason text once the label mention and any
            # human_review:* echo are gone ("(label `x`)") is dropped, so the echo alone
            # cannot pass as a reason; "(label x; the real reason)" keeps its reason.
            inner = re.sub(r"\blabel\b", "", m.group(1), flags=re.IGNORECASE)
            inner = LABEL_ONLY.sub(" ", inner)
            return m.group(0) if REASON_CONTENT.search(inner) else " "
        remainder = re.sub(r"\(([^()]*)\)", _drop_empty_echo, remainder,
                           flags=re.IGNORECASE)
        if not REASON_CONTENT.search(remainder):
            # Allow the reason on an immediate continuation or indented sub-bullet.
            has_followup = False
            for j in range(idx + 1, len(lines)):
                nxt = lines[j]
                if fenced[j]:
                    continue  # a code fence is never the reason
                if not nxt.strip():
                    break
                nxt_plain = nxt.replace("**", "").replace("__", "")
                if HUMAN_REVIEW_HEADER.match(nxt_plain):
                    break
                if re.match(r"^\s*[-*+]\s+", nxt) and not nxt.startswith((" ", "\t")):
                    break
                if REASON_CONTENT.search(nxt):
                    has_followup = True
                    break
            if not has_followup:
                errors.append(
                    "Human review assessment under Additional Notes must include a reason "
                    "(got: %r)." % raw.strip()
                )
    if not levels and not errors:
        errors.append(
            "missing Human review assessment under Additional Notes "
            "(add e.g. '- **Human review:** required|recommended|not needed — <reason>')."
        )
        return None, errors
    unique = set(levels)
    if len(unique) > 1:
        errors.append(
            "conflicting Human review assessments under Additional Notes (%s)."
            % ", ".join(sorted(unique))
        )
        return None, errors
    return (levels[0] if levels else None), errors


def parse_labels(raw):
    if not raw or not raw.strip():
        return [], None
    try:
        parsed = json.loads(raw)
    except ValueError as exc:
        return None, "invalid PR_LABELS JSON: %s" % exc
    if not isinstance(parsed, list) or not all(isinstance(x, str) for x in parsed):
        return None, "PR_LABELS must be a JSON array of label strings"
    return parsed, None


def validate(body, labels):
    """Return list of violation strings (empty when valid)."""
    violations = []
    sections = parse_sections(body)

    for key, title in REQUIRED_SECTIONS:
        if key not in sections:
            violations.append("missing required PR template section: **%s**:" % title)
        elif not has_content(sections[key]):
            violations.append(
                "empty PR template section: **%s**: (fill it in or mark N/A explicitly)." % title
            )

    if "datadog_employees" in sections:
        emp_lines = sections["datadog_employees"]
        emp_fenced = fence_flags(emp_lines)
        # Quoted template lines in a code fence document the checklist; they are not
        # the author's answers.
        unfenced = [l for l, f in zip(emp_lines, emp_fenced) if not f]
        m_sign = [m for m in map(SECURITY_SIGNING_ITEM.search, unfenced) if m]
        m_none = [m for m in map(SECURITY_NONE_ITEM.search, unfenced) if m]
        checked = any(m.group(1) != " " for m in m_sign + m_none)
        if (m_sign or m_none) and not checked:
            violations.append(
                "security review checklist in **For Datadog employees** has no option checked."
            )

    # An unfilled JIRA-XXXX placeholder on a template-shaped Jira line (the template's
    # own entry) outside a code fence is a leftover template line; prose or inline code
    # that merely mentions the placeholder is not.
    plain_lines, fenced = scan_fences_and_comments(body)
    if any(JIRA_TEMPLATE_LINE.search(line)
           for line, f in zip(plain_lines, fenced) if not f):
        violations.append("unfilled template placeholder JIRA-XXXX in the PR description.")

    level = None
    if "additional_notes" in sections:
        level, hr_errors = parse_human_review(sections["additional_notes"])
        violations.extend(hr_errors)

    hr_labels = {lbl for lbl in labels if lbl.startswith("human_review:")}
    unknown = sorted(hr_labels - HUMAN_REVIEW_LABELS)
    if unknown:
        violations.append(
            "unknown human_review label(s): %s (valid: %s)."
            % (", ".join(unknown), ", ".join(sorted(HUMAN_REVIEW_LABELS)))
        )
    known_hr = hr_labels & HUMAN_REVIEW_LABELS
    if len(known_hr) > 1:
        violations.append(
            "conflicting labels: both human_review:mandatory and human_review:recommended are set."
        )
    elif level is not None:
        expected = EXPECTED_LABELS[level]
        if known_hr != expected:
            want_str = next(iter(expected)) if expected else "none (no human_review:* label)"
            got_str = ", ".join(sorted(known_hr)) if known_hr else "none"
            violations.append(
                "Human review assessment in Additional Notes is '%s' (expects label: %s), "
                "but PR labels have: %s." % (level, want_str, got_str)
            )

    return violations


def main():
    author = os.environ.get("PR_AUTHOR", "")
    is_bot = os.environ.get("PR_IS_BOT", "false").strip().lower() == "true"
    is_fork = os.environ.get("PR_IS_FORK", "false").strip().lower() == "true"
    if is_bot or author.endswith("[bot]") or author.startswith("app/"):
        print("pr conventions: exempt (bot %s)" % (author or "unknown"))
        return 0
    if is_fork:
        print("pr conventions: exempt (fork PR)")
        return 0

    body = os.environ.get("PR_BODY", "")
    labels, err = parse_labels(os.environ.get("PR_LABELS", "[]"))
    if err:
        print("error: %s" % err, file=sys.stderr)
        return 1

    violations = validate(body, labels)
    if not violations:
        print("pr conventions: ok")
        return 0

    print("PR conventions check failed (see .agents/skills/pr-writing/SKILL.md):", file=sys.stderr)
    for v in violations:
        print("  - %s" % v, file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
