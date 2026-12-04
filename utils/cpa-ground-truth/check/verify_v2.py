# Copyright 2026, Datadog, Inc.
"""Checks the analyzer report of a real ground-truth run against the expected S1-S4 shapes and,
for virtual-thread runs, the S5-S8 shapes (checks named "vt S5: ..."; see vt_checks), and for S9 runs
the prof-viz-java request shape (checks named "h2 S9: ..."; see h2_checks, needs h2check.json from H2Check).

Usage: python3 -I verify_v2.py <runDir>
Needs <runDir>/report.json (analyzer, measure window), check.json (GtCheck) and truth.jsonl.
Writes <runDir>/verify.txt and verify.json. No edges are added: everything comes from the wire.
"""
import collections
import json
import os
import statistics
import sys


PLATFORM = ("S1", "S2", "S3", "S4")
PLATFORM_EPS = ("gt.s1", "gt.s2", "gt.s3", "gt.s4")


def load(p):
    with open(p) as f:
        return json.load(f)


def short(t):
    return (t or "").split("$")[-1]


def med(v):
    return statistics.median(v) if v else float("nan")


def sig(cp):
    return " -> ".join(f"{c['kind']}:{short(c['taskType'])}" for c in cp)


def main():
    run = sys.argv[1]
    rep = load(os.path.join(run, "report.json"))
    chk = load(os.path.join(run, "check.json"))
    by_ep = collections.defaultdict(list)
    for t in rep["traces"]:
        by_ep[t["endpoint"]].append(t)
    out, checks = [], []

    def check(name, ok, evidence, state=None):
        st = state or ("passed" if ok else "failed")
        checks.append({"name": name, "state": st, "evidence": evidence})
        out.append(f"[{st.upper()}] {name}: {evidence}")

    s = rep["summary"]
    out.append(f"run {run}: traces analyzed {s['tracesAnalyzed']} (seen {s['tracesSeen']}), "
               f"window {json.dumps(s.get('measurementWindow'))}, coverage {s['logicalCoverage']:.3f}, "
               f"median trace coverage {s['medianTraceCoverage']:.3f}, flags {s['flagCounts']}")
    for ep in sorted(by_ep):
        ts = by_ep[ep]
        c = collections.Counter(sig(t["criticalPath"]) for t in ts)
        cov = [t["coverage"] for t in ts]
        tiers = collections.defaultdict(list)
        for t in ts:
            for k in ("tier1Ms", "tier2Ms", "tier3Ms", "queueMs", "localMs", "unexplainedWaitMs", "unattributedMs"):
                tiers[k].append(t["tiers"][k])
        out.append(f"== {ep}: {len(ts)} traces, cp median {med([t['cpMs'] for t in ts]):.1f} ms, coverage median "
                   f"{med(cov):.3f} (min {min(cov):.3f}), tiers median " +
                   ", ".join(f"{k} {med(v):.1f}" for k, v in tiers.items()))
        for k, n in c.most_common(4):
            out.append(f"   {n:4d} x {k}")

    # wire: edges into the root (task 1) per scenario, from check.json (all measure-phase traces)
    sink = collections.defaultdict(collections.Counter)
    ntr = collections.Counter()
    for t in chk["traces"]:
        ntr[t["scenario"]] += 1
        kinds = collections.Counter(e["kind"] for e in t["edges"] if e["to"] == 1)
        sink[t["scenario"]][tuple(sorted(kinds.items()))] += 1
    for sc in sorted(ntr):
        with_sink = sum(n for k, n in sink[sc].items() if k)
        out.append(f"wire {sc}: traces with an edge into root {with_sink}/{ntr[sc]}; kinds {dict(sink[sc])}")
    plat = any(sc in ntr for sc in PLATFORM)
    if plat:
        for sc in ("S1", "S2", "S3"):
            with_c = sum(n for k, n in sink[sc].items() if dict(k).get("COMPLETE", 0) == 1)
            check(f"wire {sc}: one COMPLETE root sink edge per trace", with_c == ntr[sc] and ntr[sc] > 0,
                  f"{with_c}/{ntr[sc]} measure traces")
        with_j = sum(n for k, n in sink["S4"].items() if dict(k).get("JOIN_AND", 0) == 3)
        check("wire S4: 3 JOIN_AND edges into the root per trace", with_j == ntr["S4"] and ntr["S4"] > 0,
              f"{with_j}/{ntr['S4']} measure traces")

        def share(ep, pred):
            ts = by_ep.get(ep, [])
            k = sum(1 for t in ts if pred(t))
            return k, len(ts)

        def cp_types(t):
            return [(c["kind"], short(c["taskType"])) for c in t["criticalPath"]]

        def ordered(t, seq):
            """seq of (kind or None, type) appears in order in the CP."""
            i = 0
            for k, ty in cp_types(t):
                if i < len(seq) and ty == seq[i][1] and (seq[i][0] is None or seq[i][0] == k):
                    i += 1
            return i == len(seq)

        def has_edge(t, kind, frm_type, to_type):
            ty = {x["taskId"]: short(x["taskType"]) for x in t["tasks"]}
            return any(e["kind"] == kind and ty.get(e["from"]) == frm_type and ty.get(e["to"]) == to_type
                       for e in t["edges"])

        k, n = share("gt.s1", lambda t: ordered(t, [(None, "gt.s1"), ("ACTIVE", "S1Branch100"), ("ACTIVE", "S1Stage40")])
                     and has_edge(t, "JOIN_AND", "S1Branch100", "S1Stage40")
                     and not any(ty in ("S1Branch96", "S1Branch95") for _, ty in cp_types(t)))
        check("S1 CP = root -> Branch100 -JOIN_AND-> Stage40", n > 0 and k >= 0.9 * n, f"{k}/{n} traces")
        k, n = share("gt.s3", lambda t: ordered(t, [(None, "gt.s3"), ("ACTIVE", "S3Fast50"), ("ACTIVE", "S3Stage20")])
                     and has_edge(t, "JOIN_OR", "S3Fast50", "S3Stage20")
                     and not any(ty == "S3Slow120" for _, ty in cp_types(t)))
        check("S3 CP follows the 50 ms branch (JOIN_OR) -> Stage20", n > 0 and k >= 0.9 * n, f"{k}/{n} traces")

        def s4_ok(t):
            cp = t["criticalPath"]
            if not cp or cp[-1]["taskId"] != 1:
                return False
            tail = cp[-1]["durationMs"]
            mid = [c for c in cp if short(c["taskType"]) == "S4Branch100" and c["kind"] == "ACTIVE"]
            return bool(mid) and 15 <= tail <= 30 and has_edge(t, "JOIN_AND", "S4Branch100", "gt.s4") and \
                not any(short(c["taskType"]) in ("S4Branch96", "S4Branch95") for c in cp)
        k, n = share("gt.s4", s4_ok)
        tails = [t["criticalPath"][-1]["durationMs"] for t in by_ep.get("gt.s4", []) if t["criticalPath"]]
        check("S4 CP = root -> Branch100 -> root tail ~20 ms, JOIN_AND into root", n > 0 and k >= 0.9 * n,
              f"{k}/{n} traces; last CP segment median {med(tails):.2f} ms")

        # What-If: per-trace gain at 50% on the S1 100 ms branch, and the S4 root
        wi = rep["whatIf"].get("byEndpoint") or {}
        vt = {ep: g["traces"] for ep, g in (rep["verdicts"].get("byEndpoint") or {}).items()}

        def gain(ep, name_end, kind="TASK_TYPE"):
            for c in wi.get(ep, []):
                if c["kind"] == kind and short(c["name"]) == name_end:
                    return c["exactReduction50Ms"] / vt.get(ep, 1), c["componentCpMs"] / vt.get(ep, 1)
            return None, None
        g, comp = gain("gt.s1", "S1Branch100")
        check("S1 What-If 50% on Branch100 ~4 ms (3-5 ms)", g is not None and 3.0 <= g <= 5.0,
              f"gain@50% {g if g is None else round(g, 2)} ms/trace, CP share {comp if comp is None else round(comp, 2)} ms/trace")
        for ep, names in (("gt.s1", ["S1Stage40", "S1Branch96", "S1Branch95"]), ("gt.s2", ["S2Submit"]),
                          ("gt.s3", ["S3Fast50", "S3Stage20", "S3Slow120"]), ("gt.s4", ["S4Branch100", "gt.s4", "S4Branch96"])):
            for nm in names:
                g, comp = gain(ep, nm)
                out.append(f"what-if {ep} {nm}: gain@50% {g if g is None else round(g, 2)} ms/trace, "
                           f"CP share {comp if comp is None else round(comp, 2)} ms/trace")

        # S2: Pool Pivot on the saturated pool, and CP queue wait
        pools = {p["poolId"]: p for p in rep["pools"]}
        sat = pools.get("gt-saturated-")
        s2 = by_ep.get("gt.s2", [])
        qcp = [sum(c["durationMs"] for c in t["criticalPath"] if c["kind"] == "QUEUE_WAIT") for t in s2]
        if sat:
            out.append(f"pool gt-saturated-: workers {sat['workers']}, queueWaits {sat['queueWaits']}, total "
                       f"{sat['totalQueueMs']:.0f} ms, on CP {sat['cpQueueMs']:.0f} ms, busyShare {sat['busyShare']}, "
                       f"top frames {sat['topFrames']}")
            ws = sorted((w["waitMs"] for w in sat["waits"]), reverse=True)[:5]
            out.append(f"   largest listed waits (ms): {[round(x, 1) for x in ws]}")
        # Pool Pivot lists waits of included tasks only: jobs 1-3 of a trace reach no sink and are pruned,
        # so one wait per trace (the 4th job, ~90 ms, on the CP) is the expected listing.
        if sat:
            own = [1 - (w["otherTraceShare"] or 0) - (w["untracedShare"] or 0) for w in sat["waits"] if w["busyShare"] is not None]
            cp_waits = [w["waitMs"] for w in sat["waits"] if w["onCriticalPath"]]
        check("S2 queue waits surfaced by Pool Pivot on gt-saturated-",
              bool(sat) and sat["queueWaits"] >= len(s2) > 0 and sat["cpQueueMs"] > 0 and (sat["busyShare"] or 0) > 0.9
              and 80 <= med(cp_waits) <= 100,
              (f"queueWaits {sat['queueWaits']} for {len(s2)} traces (off-CP jobs pruned), CP queue {sat['cpQueueMs']:.0f} ms, "
               f"median listed CP wait {med(cp_waits):.1f} ms, pool busyShare {sat['busyShare']}, "
               f"busy samples from the waiting trace itself median {med(own):.2f}" if sat else "no gt-saturated- pool in report"))
        check("S2 CP queue wait ~90 ms (80-100) per trace", s2 and 80 <= med(qcp) <= 100,
              f"median CP QUEUE_WAIT {med(qcp):.1f} ms over {len(s2)} traces")

        # coverage: S1-S3 roots are idle ~all the time; the idle time must be explained (HANDOFF), not 100% ACTIVE
        for ep in ("gt.s1", "gt.s2", "gt.s3", "gt.s4"):
            ts = by_ep.get(ep, [])
            root_active_cp = [sum(c["durationMs"] for c in t["criticalPath"] if c["taskId"] == 1 and c["kind"] == "ACTIVE")
                              for t in ts]
            wait = [t["tiers"]["unexplainedWaitMs"] for t in ts]
            cov = [t["coverage"] for t in ts]
            if ep == "gt.s4":
                # the root is blocked in join (explained by JOIN_AND) then spins 20 ms: CP root ACTIVE ~20 ms head+tail
                ok = med(root_active_cp) < 30 and med(cov) > 0.9
            else:
                ok = med(root_active_cp) < 2 and med(wait) < 2
            check(f"{ep} Logical Coverage meaningful (root idle explained, not reported as ACTIVE)", ok,
                  f"coverage median {med(cov):.3f}, root ACTIVE on CP median {med(root_active_cp):.2f} ms, "
                  f"unexplained WAIT median {med(wait):.2f} ms")

        vb = rep["verdicts"].get("byEndpoint") or {}
        for ep in sorted(by_ep):
            v = vb.get(ep, {}).get("verdict", {})
            out.append(f"verdict {ep}: {v.get('label')} - {v.get('recommendation')} ({'; '.join(v.get('reasons', []))})")
        check("verdict per endpoint", all(ep in vb for ep in by_ep) and len([e for e in by_ep if e in PLATFORM_EPS]) == 4,
              "; ".join(f"{ep}={vb.get(ep, {}).get('verdict', {}).get('id')}" for ep in sorted(by_ep)))

        # flaw #1: activeCount of samples on the S4 root while it is parked in join
        ac = collections.Counter()
        for t in chk["traces"]:
            if t["scenario"] != "S4":
                continue
            for smp in t["samples"]:
                if smp["taskId"] == 1 and t["blockStartMs"] is not None and t["blockStartMs"] <= smp["tMs"] < t["blockEndMs"]:
                    ac[(smp["kind"], smp["activeCount"], smp["truth"])] += 1
        out.append("S4 root samples while parked in join (kind, activeCount, truthRunnable): " +
                   ", ".join(f"{k}={n}" for k, n in sorted(ac.items())))
        total = sum(ac.values())
        counted = sum(n for (kind, a, tr), n in ac.items() if a > tr)
        checks.append({"name": "S4 activeCount over-count while root parked (flaw #1, expected to persist)",
                       "state": "passed" if total else "inconclusive",
                       "evidence": f"{counted}/{total} root samples in the join window have activeCount > truth runnable"})
        out.append(f"[INFO] flaw #1: {counted}/{total} root samples in the join window have activeCount > truth runnable")

    vt_checks(rep, chk, by_ep, check, out)
    h2_checks(run, rep, check, out)

    with open(os.path.join(run, "verify.txt"), "w") as f:
        f.write("\n".join(out) + "\n")
    with open(os.path.join(run, "verify.json"), "w") as f:
        json.dump({"run": run, "checks": checks}, f, indent=1)
    print("\n".join(out))


def vt_checks(rep, chk, by_ep, check, out):
    """S5-S8 (virtual threads). Truth comes from vtphase lines via check.json; nothing is inferred."""
    traces = collections.defaultdict(list)
    for t in chk["traces"]:
        if t["scenario"] in ("S5", "S6", "S7", "S8"):
            traces[t["scenario"]].append(t)
    if not traces:
        return
    java = chk.get("java", "?")
    try:
        feature = int(java.split(".")[0].split("-")[0].split("+")[0])
    except ValueError:
        feature = 0
    out.append(f"vt run: java {java} (feature {feature}), cpus {chk.get('cpus')}, VT scheduler parallelism "
               f"{chk.get('vtParallelism')}, JFR VT events {chk.get('vtEvents')}")
    rep_t = {t["localRootSpanId"]: t for t in rep["traces"]}
    vb = rep["verdicts"].get("byEndpoint") or {}

    def frac_check(name, k, n, need, evidence):
        if n == 0:
            check(name, False, "no data: " + evidence, "inconclusive")
        else:
            check(name, k >= need * n, f"{k}/{n} ({k / n:.1%}, need {need:.0%}); {evidence}")

    def cp_types(t):
        return [(c["kind"], short(c["taskType"])) for c in t["criticalPath"]]

    def edge_types(t, kind, frm_type, to_type):
        ty = {x["taskId"]: short(x["taskType"]) for x in t["tasks"]}
        return any(e["kind"] == kind and ty.get(e["from"]) == frm_type and ty.get(e["to"]) == to_type for e in t["edges"])

    def segs(t, tid):
        return sorted((s for s in t["segments"] if s["taskId"] == tid and not s["anchor"]), key=lambda s: s["startMs"])

    def phases(tk, kind):
        return [p for p in tk.get("phases", []) if p["kind"] == kind]

    def split_at(tk, t, ph):
        """Two consecutive recorded segments of the task leave a gap covering the phase (2 ms slack)."""
        ss = segs(t, tk["taskId"])
        return any(a["endMs"] <= ph["startMs"] + 2 and b["startMs"] >= ph["endMs"] - 2 for a, b in zip(ss, ss[1:]))

    for sc in sorted(traces):
        ts = traces[sc]
        ep = "gt." + sc.lower()
        rts = [rep_t[t["localRootSpanId"]] for t in ts if t["localRootSpanId"] in rep_t]
        out.append(f"== vt {sc}: {len(ts)} traces in check.json, {len(rts)} in the analyzer report")
        cps = collections.Counter(sig(t["criticalPath"]) for t in rts)
        for k, n in cps.most_common(3):
            out.append(f"   {n:4d} x {k}")
        v = vb.get(ep, {}).get("verdict", {})
        out.append(f"   verdict {ep}: {v.get('label')}")

        off_root = [s for t in ts for s in t["samples"] if s["thread"] != t["rootThread"] and s["lrs"] == "R"]
        tr = sum(1 for s in off_root if s.get("trunc"))
        out.append(f"[INFO] vt {sc}: {tr}/{len(off_root)} samples of R off the root thread have a VT stack cut at the "
                   f"continuation return barrier (ends in 'JVM Continuation' without VirtualThread.run)")

        # G1: every truth task found
        tasks = [tk for t in ts for tk in t["truthTasks"]]
        found = sum(1 for tk in tasks if tk.get("taskId") and tk.get("matchedBy") == "class")
        by_samples = collections.Counter()
        for t in ts:
            ty = {g["taskId"]: short(g["type"]) for g in t["segments"]}
            for tk in t["truthTasks"]:
                if tk.get("matchedBy") == "samples":
                    by_samples[ty.get(tk["taskId"])] += 1
        check(f"vt {sc}: every truth task matched to a recorded task of its class", tasks and found == len(tasks),
              f"{found}/{len(tasks)} truth tasks have a LogicalTask of their class; matched only through the samples "
              f"on their code (recorded taskType) {dict(by_samples)}")

        # G2: one CPA task per truth task (P3: FutureTask/VT constructor double fork)
        hist, extra_types = collections.Counter(), collections.Counter()
        ok = 0
        for t in ts:
            forks = sum(1 for e in t["edges"] if e["kind"] == "FORK" and e["from"] == 1)
            matched = {tk["taskId"] for tk in t["truthTasks"] if tk.get("taskId")}
            extra = {s["taskId"]: s["type"] for s in t["segments"] if s["taskId"] != 1 and s["taskId"] not in matched}
            for ty in extra.values():
                extra_types[short(ty)] += 1
            hist[(forks, len(extra))] += 1
            ok += forks == len(t["truthTasks"]) and not extra
        frac_check(f"vt {sc}: one CPA task per truth task (root FORKs = truth tasks, no extra tasks)", ok, len(ts), 0.9,
                   f"(root FORK edges, extra tasks) per trace {dict(hist)}; extra task types {dict(extra_types)}; "
                   f"truth tasks per trace {len(ts[0]['truthTasks'])}")

        # G3: samples on a task's own frames carry the request's lrs and the task's id
        cls_tid = {}
        n3 = k3 = 0
        tag = collections.Counter()
        for t in ts:
            ids = {tk["cls"]: tk.get("taskId") for tk in t["truthTasks"]}
            for s in t["samples"]:
                if s.get("work") in ids:
                    n3 += 1
                    good = s["lrs"] == "R" and s["taskId"] == ids[s["work"]]
                    k3 += good
                    tag[(s["kind"], "lrs=" + s["lrs"], "taskId=" + ("own" if s["taskId"] == ids[s["work"]] else str(s["taskId"]) if s["taskId"] in (0, 1) else "other"))] += 1
        frac_check(f"vt {sc}: samples on a task's own frames carry the request lrs and that task's id", k3, n3, 0.98,
                   "(kind, lrs, taskId) " + ", ".join(f"{'/'.join(k)}={n}" for k, n in sorted(tag.items())))

        # G4: stray samples joined to the request with no task id
        joined = [s for t in ts for s in t["samples"] if s["lrs"] == "R"]
        stray = [s for s in joined if s["taskId"] == 0]
        sk = collections.Counter((s["kind"], s["thread"], s.get("work") or "-") for s in stray)
        check(f"vt {sc}: no stray samples (lrs=R, taskId=0) [<0.5% of joined samples]",
              bool(joined) and len(stray) < 0.005 * len(joined),
              f"{len(stray)}/{len(joined)} joined samples have taskId=0; top (kind, thread, work) "
              f"{sk.most_common(4)}")

        if sc == "S5":
            k, n, bad = 0, 0, collections.Counter()
            for t in rts:
                cp = t["criticalPath"]
                good = (any(ty == "S5Work0" and kd == "ACTIVE" for kd, ty in cp_types(t)) and cp and cp[-1]["taskId"] == 1
                        and not any(ty in ("S5Work1", "S5Work2", "S5Work3") for _, ty in cp_types(t))
                        and edge_types(t, "JOIN_AND", "S5Work0", "gt.s5") and 90 <= t["cpMs"] <= 115)
                n += 1
                k += good
                if not good:
                    bad[sig(cp)] += 1
            frac_check("vt S5: CP = root -> S5Work0 -JOIN_AND-> root, ~100 ms (90-115)", k, n, 0.9,
                       f"cp median {med([t['cpMs'] for t in rts]):.1f} ms; other CPs {bad.most_common(2)}")
            n = k = 0
            nseg = collections.Counter()
            for t in ts:
                for tk in t["truthTasks"]:
                    if not tk.get("taskId"):
                        continue
                    n += 1
                    nseg[len(segs(t, tk["taskId"]))] += 1
                    sl = phases(tk, "sleep")
                    k += bool(sl) and split_at(tk, t, sl[0])
            frac_check("vt S5: each S5Work task has >= 2 segments, split at its 20 ms sleep", k, n, 0.9,
                       f"segments per task {dict(sorted(nseg.items()))}")
            ac = collections.Counter()
            for t in ts:
                for s in t["samples"]:
                    if s["kind"] == "CPU" and (s.get("work") or "").startswith("S5Work"):
                        ac[s["activeCount"] - s["truth"]] += 1
            frac_check("vt S5: activeCount = truth runnable on CPU samples of VT work", ac.get(0, 0), sum(ac.values()), 0.9,
                       f"activeCount - truth histogram {dict(sorted(ac.items()))}")
            acw = collections.Counter()
            for t in ts:
                tasks5 = [tk for tk in t["truthTasks"] if phases(tk, "sleep")]
                if len(tasks5) != 4:
                    continue
                lo = max(phases(tk, "sleep")[0]["startMs"] for tk in tasks5) + 1
                hi = min(phases(tk, "sleep")[0]["endMs"] for tk in tasks5) - 1
                for s in t["samples"]:
                    if s["lrs"] == "R" and lo <= s["tMs"] < hi:
                        acw[(s["kind"], s["thread"] == t["rootThread"], s["activeCount"])] += 1
            nw = sum(acw.values())
            kw = sum(n for (kd, root, a), n in acw.items() if a <= 1)
            frac_check("vt S5: carriers released while all 4 VTs sleep (samples of R: activeCount <= 1, the parked root)",
                       kw, nw, 0.9, "(kind, on root thread, activeCount) " + ", ".join(f"{k}={v}" for k, v in sorted(acw.items())))
            f1 = sum(v for (kd, root, a), v in acw.items() if a == 1)
            out.append(f"[INFO] vt S5 flaw #1: {f1}/{nw} samples of R in the all-asleep window have activeCount 1 (truth 0)")
            wall = sum(1 for t in ts for s in t["samples"] if s["kind"] == "WALL" and (s.get("work") or "").startswith("S5Work"))
            cpu = sum(1 for t in ts for s in t["samples"] if s["kind"] == "CPU" and (s.get("work") or "").startswith("S5Work"))
            check("vt S5: wall-clock samples reach VT work", wall > 0,
                  f"{wall} WALL vs {cpu} CPU samples on S5Work frames over {len(ts)} traces")

        if sc == "S6":
            pinned_jdk = feature < 24
            n = k = 0
            nseg = collections.Counter()
            for t in ts:
                for tk in t["truthTasks"]:
                    if not tk.get("taskId"):
                        continue
                    n += 1
                    ss = segs(t, tk["taskId"])
                    nseg[len(ss)] += 1
                    pin, sl = phases(tk, "pinned"), phases(tk, "sleep")
                    if pinned_jdk:
                        k += len(ss) == 1 and bool(pin) and ss[0]["startMs"] <= pin[0]["startMs"] + 2 and ss[0]["endMs"] >= pin[0]["endMs"] - 2
                    else:
                        k += bool(sl) and split_at(tk, t, sl[0])
            want = ("JDK %d pins: one segment covering the synchronized block" % feature if pinned_jdk
                    else "JDK %d does not pin (JEP 491): split at the sleep" % feature)
            frac_check(f"vt S6: segment shape matches pinning semantics ({want})", k, n, 0.9,
                       f"segments per task {dict(sorted(nseg.items()))}")
            sleeps = [p for t in ts for tk in t["truthTasks"] for p in phases(tk, "sleep")]
            same = sum(1 for p in sleeps if p["carrier"] == p["carrierAfter"])
            if pinned_jdk:
                check("vt S6: truth: pinned VT keeps its carrier across the sleep (harness validity)",
                      bool(sleeps) and same == len(sleeps), f"{same}/{len(sleeps)} sleeps resume on the same carrier")
                pe = (chk.get("vtEvents") or {}).get("jdk.VirtualThreadPinned", 0)
                check("vt S6: jdk.VirtualThreadPinned events in the profiler dumps", pe > 0,
                      f"{pe} events decoded", None if pe > 0 else "inconclusive")
            else:
                out.append(f"[INFO] vt S6: {same}/{len(sleeps)} sleeps resumed on the same carrier (no pinning on JDK {feature})")

        if sc == "S7":
            carriers = set()
            for t in ts:
                for tk in t["truthTasks"]:
                    for p in tk.get("phases", []):
                        carriers.update((p["carrier"], p["carrierAfter"]))
            check("vt S7: truth shows <= 2 carriers (run valid)", 0 < len(carriers) <= 2 and chk.get("vtParallelism") == "2",
                  f"carriers {sorted(carriers)}; parallelism {chk.get('vtParallelism')}")
            errs, by_rank = [], collections.defaultdict(list)
            n = k = 0
            for t in ts:
                order = sorted((tk for tk in t["truthTasks"]), key=lambda tk: tk["truthStartMs"])
                for r, tk in enumerate(order):
                    tq = tk["truthStartMs"] - tk["truthSubmitMs"]
                    by_rank[r].append(tq)
                    if tk.get("taskId") and tk.get("recReadyMs") is not None:
                        rq = tk["recStartMs"] - tk["recReadyMs"]
                        n += 1
                        errs.append(rq - tq)
                        k += abs(rq - tq) <= 3
                    elif tk.get("taskId"):
                        n += 1
            out.append("vt S7 truth queue wait by start rank (median ms): " +
                       ", ".join(f"{med(v):.1f}" for r, v in sorted(by_rank.items())))
            frac_check("vt S7: recorded queue wait (start - ready) within 3 ms of truth (start - submit)", k, n, 0.9,
                       f"error median {med(errs):.2f} ms, max |err| {max((abs(e) for e in errs), default=float('nan')):.2f} ms")
            k, n, bad = 0, 0, collections.Counter()
            for t in ts:
                rt = rep_t.get(t["localRootSpanId"])
                if not rt:
                    continue
                n += 1
                # wave 4 = the two tasks that started last; they end within clock noise of each other
                wave4 = {tk["cls"] for tk in sorted(t["truthTasks"], key=lambda tk: tk["truthStartMs"])[-2:]}
                q = sum(c["durationMs"] for c in rt["criticalPath"] if c["kind"] == "QUEUE_WAIT")
                acts = [ty for kd, ty in cp_types(rt) if kd == "ACTIVE" and ty.startswith("S7Work")]
                good = 70 <= rt["cpMs"] <= 95 and len(acts) == 1 and acts[0] in wave4 and q >= 50
                k += good
                if not good:
                    bad[sig(rt["criticalPath"])] += 1
            frac_check("vt S7: CP ~80 ms (70-95) through one wave-4 task (2 latest starts), >= 50 ms QUEUE_WAIT", k, n, 0.9,
                       f"cp median {med([t['cpMs'] for t in rts]):.1f} ms; other CPs {bad.most_common(2)}")
            pools_rec = collections.Counter(tk.get("pool") for t in ts for tk in t["truthTasks"] if tk.get("taskId"))
            pp = {p["poolId"]: p["queueWaits"] for p in rep["pools"]}
            named = [p for p in pools_rec if p]
            check("vt S7: Pool Pivot names the carrier pool (non-empty poolId with the S7 queue waits)",
                  bool(named) and any(pp.get(p, 0) >= len(ts) for p in named),
                  f"recorded poolId of S7 tasks {dict(pools_rec)}; report pools {pp}")

        if sc == "S8":
            with_j = sum(1 for t in ts if sum(1 for e in t["edges"] if e["to"] == 1 and e["kind"] == "JOIN_AND") == 3)
            check("vt S8: 3 JOIN_AND edges into the VT root per trace", with_j == len(ts) and ts, f"{with_j}/{len(ts)} traces")
            k, n, bad = 0, 0, collections.Counter()
            for t in rts:
                cp = t["criticalPath"]
                good = (bool(cp) and cp[-1]["taskId"] == 1 and 15 <= cp[-1]["durationMs"] <= 30
                        and ("ACTIVE", "S8Branch100") in cp_types(t) and edge_types(t, "JOIN_AND", "S8Branch100", "gt.s8")
                        and not any(ty in ("S8Branch96", "S8Branch95") for _, ty in cp_types(t)))
                n += 1
                k += good
                if not good:
                    bad[sig(cp)] += 1
            frac_check("vt S8: CP = VT root -> Branch100 -> root tail ~20 ms (15-30)", k, n, 0.9,
                       f"last CP segment median {med([t['criticalPath'][-1]['durationMs'] for t in rts if t['criticalPath']]):.2f} ms; "
                       f"other CPs {bad.most_common(2)}")
            ac = collections.Counter()
            for t in ts:
                ends = [tk["truthEndMs"] for tk in t["truthTasks"]]
                if t["blockStartMs"] is None or not ends:
                    continue
                for s in t["samples"]:
                    if s["lrs"] == "R" and t["blockStartMs"] + 1 <= s["tMs"] < min(ends) - 1:
                        ac[(s["kind"], s["activeCount"], s["truth"])] += 1
            frac_check("vt S8: activeCount = truth (3 branches) while the VT root waits", 
                       sum(v for (kd, a, tr), v in ac.items() if a == tr), sum(ac.values()), 0.9,
                       "(kind, activeCount, truth) " + ", ".join(f"{k}={v}" for k, v in sorted(ac.items())))
            tail = collections.Counter()
            for t in ts:
                for s in t["samples"]:
                    if s.get("work") == "rootTail" and s["kind"] == "CPU":
                        tail[(s["lrs"], s["taskId"], s["activeCount"])] += 1
            frac_check("vt S8: root tail CPU samples carry the root span, taskId 1 and activeCount 1",
                       tail.get(("R", 1, 1), 0), sum(tail.values()), 0.9,
                       "(lrs, taskId, activeCount) " + ", ".join(f"{k}={v}" for k, v in sorted(tail.items())))


S9_OUTBOUND = "gt.GroundTruth$S9Outbound"
S9_QUERY = "gt.GroundTruth$S9QueryService$$Lambda"


def h2_checks(run, rep, check, out):
    """S9 (H2): wire facts per trace from h2check.json (H2Check), CP and coverage from report.json.

    Truth: the root ends when the flush listener finishes the span on the event loop; the true last task
    is S9Outbound, which completed the response there. A trace missing from the report fails the CP and
    coverage checks (counted in n). H2_MESSAGE_TASK_BOUND (default 8) bounds the per-message tasks.
    """
    p = os.path.join(run, "h2check.json")
    if not os.path.exists(p):
        return
    h2 = load(p)
    ts = h2["traces"]
    if not ts:
        return
    bound = int(os.environ.get("H2_MESSAGE_TASK_BOUND", "8"))
    rep_t = {t["localRootSpanId"]: t for t in rep["traces"]}
    n = len(ts)
    meta = h2.get("meta", {})
    out.append(f"== h2 S9: {n} measure traces (H2Check), {sum(1 for t in ts if t['localRootSpanId'] in rep_t)} in the "
               f"analyzer report; budget {h2['budget']}; " +
               ", ".join(f"{k} {v}" for k, v in meta.items() if k.startswith("s9")))

    def frac(name, k, n, need, evidence):
        if n == 0:
            check(name, False, "no data: " + evidence, "inconclusive")
        else:
            check(name, k >= need * n, f"{k}/{n} ({k / n:.1%}, need {need:.0%}); {evidence}")

    def pct(v, q):
        v = sorted(v)
        return v[min(len(v) - 1, int(q * len(v)))] if v else float("nan")

    tr = [t["truth"] for t in ts]
    out.append("   truth medians (ms from root start): grpc complete {:.1f}, query start {:.1f}, last part end {:.1f}, "
               "query end {:.1f}, outbound start {:.1f}, response complete {:.1f}, span finish {:.1f}; message active "
               "{:.1f}, transport in context {:.2f}".format(*(med([x[k] for x in tr]) for k in (
                   "grpcCompleteMs", "queryStartMs", "lastPartEndMs", "queryEndMs", "outboundStartMs",
                   "responseCompleteMs", "spanFinishMs", "messageActiveMs", "transportInContextMs"))))
    frac("h2 S9: truth: S9Outbound completes the response on the event loop and the span finishes there (harness validity)",
         sum(1 for x in tr if x["valid"]), n, 1.0,
         f"response threads {dict(collections.Counter(x['responseThread'] for x in tr))}, span finish threads "
         f"{dict(collections.Counter(x['spanFinishThread'] for x in tr))}, transport threads "
         f"{dict(collections.Counter(x['transportThread'] for x in tr))}")

    # CP from the root to the true last task (S9Outbound), through the query lambda
    k, bad = 0, collections.Counter()
    for t in ts:
        rt = rep_t.get(t["localRootSpanId"])
        if not rt:
            bad["not in report"] += 1
            continue
        cp = rt["criticalPath"]
        nonroot = [c for c in cp if c["taskId"] != 1]
        good = (bool(cp) and cp[0]["taskId"] == 1 and bool(nonroot) and nonroot[-1]["taskType"] == S9_OUTBOUND
                and any(c["kind"] == "ACTIVE" and c["taskType"] == S9_QUERY for c in cp))
        k += good
        if not good:
            bad[sig(cp)[:160]] += 1
    frac("h2 S9: CP = root -> ... -> query lambda -> ... -> S9Outbound (true last task) -> root sink", k, n, 0.9,
         f"cp median {med([rep_t[t['localRootSpanId']]['cpMs'] for t in ts if t['localRootSpanId'] in rep_t]):.1f} ms vs "
         f"truth root median {med([t['truthRootMs'] for t in ts]):.1f} ms; other CPs {bad.most_common(2)}")

    cov = [rep_t[t["localRootSpanId"]]["coverage"] for t in ts if t["localRootSpanId"] in rep_t]
    flags = collections.Counter(f for t in ts if t["localRootSpanId"] in rep_t for f in rep_t[t["localRootSpanId"]]["flags"])
    cov_all = cov + [0.0] * (n - len(cov))
    check("h2 S9: Logical Coverage >= 80% (median over S9 traces; a trace missing from the report counts as 0)",
          bool(cov) and med(cov_all) >= 0.8,
          f"median {med(cov_all):.3f}, p10 {pct(cov_all, 0.1):.3f}, p90 {pct(cov_all, 0.9):.3f} over {n} traces "
          f"({len(cov)} in the report); report flags {dict(flags)}")

    k = sum(1 for t in ts if len(t["sinkEdges"]) == 1 and t["sinkCompleteFromOutbound"] == 1)
    hist = collections.Counter(tuple(sorted(f"{e['kind']}:{e['fromType'].split('$')[-1]}" for e in t["sinkEdges"])) for t in ts)
    frac("h2 S9: exactly one sink edge into the root, COMPLETE from the S9Outbound task", k, n, 0.9,
         f"edges into root per trace {dict(hist.most_common(4))}; traces with a recorded S9Outbound task "
         f"{sum(1 for t in ts if t['outboundTaskIds'])}")

    # granted budget = base + adaptive extra, capped at the per-request max; the extra drawn is not on the wire,
    # so the bound is the cap. A trace past it, or truncated, must carry BUDGET_EXHAUSTED with a truncation time.
    k = sum(1 for t in ts if t["regularEvents"] <= t["budgetMax"] - 1 or (t["budgetFlag"] and t["truncKnown"]))
    ex = [t for t in ts if t["exhausted"]]
    frac("h2 S9: events per request at most the granted budget (base + adaptive extra, capped at the per-request max), "
         "or the anchor carries BUDGET_EXHAUSTED with a truncation time", k, n, 0.9,
         f"exhausted {len(ex)}/{n} (flagged {sum(1 for t in ex if t['flagged'])}); events median "
         f"{med([t['events'] for t in ts]):.0f}, max {max(t['events'] for t in ts)}; anchor flags "
         f"{dict(collections.Counter(t['anchorFlags'] for t in ts))}; events stop at median "
         f"{med([t['eventsStopFrac'] for t in ts]):.0%} of the root (exhausted traces {med([t['eventsStopFrac'] for t in ex]):.0%})")

    selfk = collections.Counter()
    selft = collections.Counter()
    for t in ts:
        selfk.update(t["selfEdges"])
        selft.update(t["selfEdgeTaskTypes"])
    tot = sum(sum(t["edgeKinds"].values()) for t in ts)
    check("h2 S9: no self-edges (from == to)", sum(selfk.values()) == 0,
          f"{sum(selfk.values())}/{tot} edges are self-edges ({sum(selfk.values()) / max(1, tot):.1%}); by kind "
          f"{dict(selfk)}; by task type {dict(selft.most_common(4))}; traces with any "
          f"{sum(1 for t in ts if t['selfEdges'])}/{n}")

    k = sum(1 for t in ts if t["rootTransportSegments"] == 0)
    rs = collections.Counter()
    for t in ts:
        rs.update(t["rootSegmentsByPool"])
    frac("h2 S9: transport callbacks create no root segments (no user work runs in them)", k, n, 0.9,
         f"root segments on epollEventLoopGroup per trace median {med([t['rootTransportSegments'] for t in ts]):.0f}; "
         f"root segments by pool (all traces) {dict(rs)}")

    k = sum(1 for t in ts if t["messageTasks"] <= bound)
    frac(f"h2 S9: per-message tasks per trace <= {bound} (S9SerializingExecutor / S9MessagesAvailable)", k, n, 0.9,
         f"median {med([t['messageTasks'] for t in ts]):.0f}, max {max(t['messageTasks'] for t in ts)} recorded "
         f"message tasks for {med([x['messages'] for x in tr]):.0f} messages; recorded tasks per trace median "
         f"{med([t['recordedTasks'] for t in ts]):.0f}; edges to tasks that never emit per trace median "
         f"{med([t['unknownTaskIds'] for t in ts]):.0f}")

    if meta.get("s9Flow") == "inline":
        h2_flow_checks(ts, rep_t, frac)
    if meta.get("s9FlowReattach") == "true":
        h2_flow_reattach_checks(ts, rep_t, frac)


S9_FLOW_STAGES = ("S9ErrorResume", "S9ResponseFlow")
# analyzer queue wait allowed on an inline-run flow stage beyond the truth gap (cross-thread TSC skew, rounding)
FLOW_QUEUE_TOL_MS = 1.0


def h2_flow_checks(ts, rep_t, frac):
    """S9 flow=inline: Micronaut's response flow (exceptionallyCompose(S9ErrorResume).whenComplete(S9ResponseFlow))
    is registered at request start and runs inline on the query thread once the controller completes. Truth:
    S9.responseFlow starts on the S9.query thread within 1 ms of the query's end, so neither stage waits in a
    queue; the query task completes the error-resume stage's input.
    """
    n = len(ts)
    frac("h2 S9 flow=inline: truth: the response flow runs inline on the query thread right after the controller "
         "completes (harness validity)", sum(1 for t in ts if t["flowTruth"]["inline"]), n, 1.0,
         f"gap query end -> flow start median {med([t['flowTruth']['gapMs'] for t in ts]):.3f} ms; flow threads "
         f"{dict(collections.Counter(t['flowTruth']['thread'].rstrip('0123456789') for t in ts))}")

    k = sum(1 for t in ts if "COMPLETE:S9QueryService$$Lambda" in t["flowStages"]["S9ErrorResume"]["in"])
    hist = collections.Counter(tuple(sorted(t["flowStages"]["S9ErrorResume"]["in"])) for t in ts)
    frac("h2 S9 flow=inline: the error-resume stage gets a COMPLETE edge from the query task that completes its input",
         k, n, 0.9, f"edges into S9ErrorResume per trace {dict(hist.most_common(3))}; traces with a recorded "
         f"S9ErrorResume task {sum(1 for t in ts if t['flowStages']['S9ErrorResume']['ids'])}")

    k, waits, bad = 0, [], collections.Counter()
    for t in ts:
        rt = rep_t.get(t["localRootSpanId"])
        if not rt:
            bad["not in report"] += 1
            continue
        limit = t["flowTruth"]["gapMs"] + FLOW_QUEUE_TOL_MS
        ok = True
        for stage in S9_FLOW_STAGES:
            tasks = [x for x in rt["tasks"] if x["taskType"] == "gt.GroundTruth$" + stage and not x["pruned"]]
            if not tasks:
                bad[f"{stage} not in the analyzed graph"] += 1
                ok = False
                continue
            q = max(x["queueMs"] for x in tasks)
            waits.append(q)
            if q > limit:
                bad[f"{stage} queue wait > truth gap + {FLOW_QUEUE_TOL_MS} ms (cause {tasks[0].get('readyCause')})"] += 1
                ok = False
        k += ok
    frac(f"h2 S9 flow=inline: the inline flow stages wait in no queue (analyzer queue wait <= truth gap + "
         f"{FLOW_QUEUE_TOL_MS} ms)", k, n, 0.9,
         f"stage queue wait median {med(waits) if waits else float('nan'):.3f} ms, max "
         f"{max(waits) if waits else float('nan'):.3f} ms; failures {bad.most_common(3)}")


S9_RESPONSE_FLOW = "gt.GroundTruth$S9ResponseFlow"


def h2_flow_reattach_checks(ts, rep_t, frac):
    """S9 flowReattach: S9ResponseFlow submits S9Outbound inside the re-attached stored request context, which
    names no CPA task (Micronaut's execution-flow lambda before OutboundAccessImpl writes). Truth: the write is
    the response flow's work, so S9Outbound's FORK comes from the S9ResponseFlow task, and the CP from the root
    sink runs S9ResponseFlow -> S9Outbound -> root.
    """
    n = len(ts)
    hist = collections.Counter(tuple(sorted(t["outboundForkFrom"])) for t in ts)
    k = sum(1 for t in ts if t["outboundForkFrom"] and set(t["outboundForkFrom"]) == {"S9ResponseFlow"})
    frac("h2 S9 flow reattach: S9Outbound is forked by the S9ResponseFlow task that re-attached the request "
         "context, not by the root", k, n, 0.9, f"FORK sources into S9Outbound per trace {dict(hist.most_common(3))}")

    k, bad = 0, collections.Counter()
    for t in ts:
        rt = rep_t.get(t["localRootSpanId"])
        if not rt:
            bad["not in report"] += 1
            continue
        cp = rt["criticalPath"]
        types = [c["taskType"] for c in cp]
        last_out = len(types) - 1 - types[::-1].index(S9_OUTBOUND) if S9_OUTBOUND in types else -1
        good = (last_out >= 0 and S9_RESPONSE_FLOW in types[:last_out]
                and all(c["taskId"] == 1 for c in cp[last_out + 1:]))
        k += good
        if not good:
            bad[sig(rt["criticalPath"])[:160]] += 1
    frac("h2 S9 flow reattach: the CP from the root sink runs S9ResponseFlow -> S9Outbound -> root", k, n, 0.9,
         f"other CPs {bad.most_common(2)}")


if __name__ == "__main__":
    main()
