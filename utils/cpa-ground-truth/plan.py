#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Maps the requested scenarios to the runs of the CPA ground-truth harness.

Usage: plan.py <S1,S2,...>    prints one |-separated line per run:
    run|scenarios|main-class|lib-groups|jvm-options|analysis|scenario-argument
plan.py --list              prints the scenario catalog.
Exit code 2 on an unknown scenario or an empty list.

Scenarios share a JVM only where the checks were proven that way: S1-S4, S5/S6/S8, S13 with S13V.
S7 needs the two-carrier virtual-thread scheduler and every other scenario its own app.
"""
import sys

GRPC_OFF = "-Ddd.integration.grpc-server.enabled=false"  # the gRPC server stands for another process

# run name -> (scenarios in it, main class, lib groups, jvm options, analysis, scenario argument)
# The scenario argument is what the app's main class takes: None = the chosen scenarios, "" = none.
RUNS = {
    "plat": (["S1", "S2", "S3", "S4"], "gt.GroundTruth", ["core"], "", "std", None),
    "vt": (["S5", "S6", "S8"], "gt.GroundTruth", ["core"], "", "std", None),
    "s7": (["S7"], "gt.GroundTruth", ["core"],
           "-Djdk.virtualThreadScheduler.parallelism=2 -Djdk.virtualThreadScheduler.maxPoolSize=2", "std", None),
    "s9": (["S9"], "gt.GroundTruth", ["core"], "", "std", None),
    "s10": (["S10"], "gt.GroundTruthGrpc", ["core", "grpc"], GRPC_OFF, "std+grpc", "S10"),
    "s11": (["S11"], "gt.GroundTruthNetty", ["core", "netty"], "", "netty", "S11"),
    "s12": (["S12"], "gt.GroundTruthTrunc", ["core"], "", "trunc-complete", ""),
    # budget 2000: with the agent default of 5000 the scenario no longer cuts more than 50 ms
    "s12t": (["S12T"], "gt.GroundTruthTrunc", ["core"],
             "-Ddd.profiling.cpa.budget=2000 -Ddd.profiling.cpa.budget.extra.rate=0", "trunc-truncated", ""),
    "s12r": (["S12R"], "gt.GroundTruthRemote", ["core", "grpc"], GRPC_OFF, "s12r", ""),
    # the unpark edge exists only with the park hook on; S13 and S13V always run together
    "s13": (["S13", "S13V"], "gt.GroundTruth", ["core"], "-Ddd.profiling.cpa.park.edges=true", "s13", None),
}
BOTH = {"S13", "S13V"}


def plan(requested):
    names = [s.strip().upper() for s in requested.split(",") if s.strip()]
    if not names:
        raise ValueError("no scenario given")
    known = {m for members, *_ in RUNS.values() for m in members}
    unknown = [n for n in names if n not in known]
    if unknown:
        raise ValueError("unknown scenario " + ", ".join(unknown) + " (known: " + ", ".join(sorted(known)) + ")")
    out = []
    for run, (members, main_cls, libs, opts, analysis, arg) in RUNS.items():
        chosen = [m for m in members if m in names]
        if BOTH & set(chosen):
            chosen = members
        if chosen:
            out.append((run, ",".join(chosen), main_cls, ",".join(libs), opts, analysis,
                        ",".join(chosen) if arg is None else arg))
    return out


def main(argv):
    if argv[1:] == ["--list"]:
        for run, (members, main_cls, libs, opts, analysis, _) in RUNS.items():
            print("%-5s %-14s %-20s libs=%s checks=%s %s" % (run, ",".join(members), main_cls, "+".join(libs), analysis, opts))
        return 0
    if len(argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        rows = plan(argv[1])
    except ValueError as e:
        print("plan.py: %s" % e, file=sys.stderr)
        return 2
    for row in rows:
        print("|".join(row))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
