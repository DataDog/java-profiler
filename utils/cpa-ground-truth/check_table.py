#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Prints the check table of a ground-truth harness run.

Usage: check_table.py <outDir> <run>=<file>[,<file>...] ...
Each <outDir>/<run>/<file> holds "[PASSED|FAILED|INCONCLUSIVE|BLOCKED] <check>" lines written by a
verify script. A file that is missing or has no such line is one BLOCKED row: a run that produced no
verdict never counts as passed. "[INFO]" lines are listed but are not checks and never change the verdict.
Exit code: 1 if any check FAILED, else 3 if any is INCONCLUSIVE or BLOCKED, else 0.
"""
import os
import re
import sys

STATES = ("PASSED", "FAILED", "INCONCLUSIVE", "BLOCKED")
LINE = re.compile(r"^\[(PASSED|FAILED|INCONCLUSIVE|BLOCKED|INFO)\]\s*(.*)$")


def rows_of(out_dir, run, name):
    path = os.path.join(out_dir, run, name)
    if not os.path.isfile(path):
        return [(run, "BLOCKED", "no %s was written" % name)]
    rows = []
    with open(path, errors="replace") as f:
        for line in f:
            m = LINE.match(line.rstrip("\n"))
            if m:
                rows.append((run, m.group(1), m.group(2)))
    if not any(state != "INFO" for _, state, _ in rows):
        rows.append((run, "BLOCKED", "%s holds no check line" % name))
    return rows


def build(out_dir, specs):
    rows = []
    for spec in specs:
        run, _, files = spec.partition("=")
        for name in files.split(","):
            rows.extend(rows_of(out_dir, run, name))
    return rows


def verdict(rows):
    states = {state for _, state, _ in rows if state != "INFO"}
    if "FAILED" in states:
        return 1
    if states & {"INCONCLUSIVE", "BLOCKED"} or not states:
        return 3
    return 0


def render(rows):
    lines = ["%-6s %-12s %s" % ("run", "state", "check")]
    lines += ["%-6s %-12s %s" % row for row in rows]
    counts = {s: sum(1 for _, state, _ in rows if state == s) for s in STATES}
    lines.append("")
    lines.append("TOTAL " + "  ".join("%s %d" % (s.lower(), counts[s]) for s in STATES)
                 + "  (%d checks, %d info lines)" % (sum(counts.values()), len(rows) - sum(counts.values())))
    return "\n".join(lines)


def main(argv):
    if len(argv) < 3:
        print(__doc__, file=sys.stderr)
        return 2
    rows = build(argv[1], argv[2:])
    print(render(rows))
    return verdict(rows)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
