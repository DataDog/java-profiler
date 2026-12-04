# Copyright 2026, Datadog, Inc.
"""S10 (real grpc-java) checks, named "grpc S10: ...", from the analyzer report and truth.jsonl.

Usage: python3 -I verify_grpc.py <runDir>      Writes <runDir>/verify-grpc.txt and verify-grpc.json.

Truth (GroundTruthGrpc): per request, call 0 is a unary call the root joins, calls 1-4 are concurrent streaming
calls the root joins together, then the root spins the tail and ends. Remote-wait window of call c:
W_c = [max(call start, caller wait start), min(client completion, caller wait end)], the time the call is
outstanding while the root waits on it. Truth local time = [root start, root end] minus the union of the W_c.
Report times are relative to the recorded root start; truth times relative to the truth root start (both are
taken next to the span start), compared with TOL_MS.

A CP segment counts as remote when its kind is REMOTE, when it (or its task) names an S10 gRPC method (fields
remote{service,method} / remoteService+remoteMethod, or a taskType containing "<service>/<Method>"), or when it is
ACTIVE on a task type the analyzer classes as external (Options.externalTaskType), because the analyzer then
reports that time as explained external time. The method name of a remote segment is taken from the same fields.
"""
import collections
import json
import os
import re
import statistics
import sys

TOL_MS = 1.0  # cross-thread / recorded-vs-truth root start skew
MESSAGE_TASK_BOUND = int(os.environ.get("GRPC_MESSAGE_TASK_BOUND", "8"))
# the analyzer's default Options.externalTaskType
EXTERNAL = re.compile(r"(?i).*\b(rpc|http|grpc|jdbc|sql|redis|kafka|s3|client|external)\b.*")
TRANSPORT = re.compile(r"^grpc-\w+-(worker|boss)-ELG")
U64 = (1 << 64) - 1


def load(p):
    with open(p) as f:
        return json.load(f)


def med(v):
    return statistics.median(v) if v else float("nan")


def pct(v, q):
    v = sorted(v)
    return v[min(len(v) - 1, int(q * len(v)))] if v else float("nan")


def short(t):
    return (t or "").split("$")[-1]


def sig(cp):
    return " -> ".join(f"{c['kind']}:{short(c['taskType'])}" for c in cp)


def inter(a, b):
    """Length of the intersection of [a0,a1] with the union of the sorted disjoint intervals b."""
    return sum(max(0.0, min(a[1], y) - max(a[0], x)) for x, y in b)


def union(iv):
    out = []
    for x, y in sorted(i for i in iv if i[1] > i[0]):
        if out and x <= out[-1][1]:
            out[-1][1] = max(out[-1][1], y)
        else:
            out.append([x, y])
    return [tuple(i) for i in out]


def complement(iv, lo, hi):
    out, cur = [], lo
    for x, y in iv:
        if x > cur:
            out.append((cur, min(x, hi)))
        cur = max(cur, y)
    if cur < hi:
        out.append((cur, hi))
    return [i for i in out if i[1] > i[0]]


def method_of(obj, service):
    """Full gRPC method name named by a CP segment or task, or None."""
    if not obj:
        return None
    r = obj.get("remote")
    if isinstance(r, dict) and r.get("method"):
        m = r["method"]
        return m if "/" in m else f"{r.get('service', '')}/{m}"
    if obj.get("remoteMethod"):
        m = obj["remoteMethod"]
        return m if "/" in m else f"{obj.get('remoteService', '')}/{m}"
    x = re.search(re.escape(service) + r"/(\w+)", obj.get("taskType") or "")
    return x.group(0) if x else None


def main():
    run = sys.argv[1]
    rep = load(os.path.join(run, "report.json"))
    lines = [json.loads(l) for l in open(os.path.join(run, "truth.jsonl"))]
    meta = next(l for l in lines if l["type"] == "meta")
    service = meta.get("s10Service", "gt.s10.TruthService")
    unary_m, stream_m = f"{service}/Unary", f"{service}/Stream"
    reqs, calls, msgs = {}, collections.defaultdict(dict), collections.defaultdict(dict)
    for l in lines:
        if l.get("scenario") != "S10" or l.get("phase") != "measure":
            continue
        lrs = str(int(l["localRootSpanId"]) & U64)
        if l["type"] == "request":
            reqs[lrs] = l
        elif l["type"] == "s10call":
            calls[lrs][l["call"]] = l
        elif l["type"] == "s10msg":
            msgs[lrs][l["call"]] = l
    rep_t = {t["localRootSpanId"]: t for t in rep["traces"]}
    out, checks = [], []

    def check(name, ok, evidence, state=None):
        st = state or ("passed" if ok else "failed")
        checks.append({"name": name, "state": st, "evidence": evidence})
        out.append(f"[{st.upper()}] {name}: {evidence}")

    def frac(name, k, n, need, evidence):
        if n == 0:
            check(name, False, "no data: " + evidence, "inconclusive")
        else:
            check(name, k >= need * n, f"{k}/{n} ({k / n:.1%}, need {need:.0%}); {evidence}")

    n = len(reqs)
    out.append(f"run {run}: {n} S10 measure requests, {sum(1 for x in reqs if x in rep_t)} in the analyzer report; "
               f"meta " + ", ".join(f"{k} {v}" for k, v in meta.items() if k.startswith("s10") or k == "grpcVersion"))
    if n == 0:
        check("grpc S10: measure requests present", False, "no S10 measure requests in truth.jsonl", "inconclusive")
        return finish(run, out, checks)

    # ---- truth per request (ms from the truth root start)
    T = {}
    bad_truth = collections.Counter()
    for lrs, r in reqs.items():
        t0 = r["rootStartNs"]

        def rel(ns):
            return (ns - t0) / 1e6
        cs = calls[lrs]
        ok = len(cs) == 5 and set(cs) == {0, 1, 2, 3, 4}
        win, info = {}, {}
        for c, x in cs.items():
            w0, w1 = rel(max(x["startNs"], x["waitStartNs"])), rel(min(x["endNs"], x["waitEndNs"]))
            win[c] = (w0, max(w0, w1))
            info[c] = {"start": rel(x["startNs"]), "end": rel(x["endNs"]), "srvStart": rel(x["serverStartNs"]),
                       "srvEnd": rel(x["serverEndNs"]), "endThread": x["endThread"]}
            reasons = []
            if not x["serverOk"]:
                reasons.append("server truth missing")
            if not (x["startNs"] <= x["serverStartNs"] <= x["serverEndNs"] <= x["endNs"]):
                reasons.append("server interval not inside the client call")
            if not (x["waitStartNs"] <= x["endNs"] <= x["waitEndNs"]):
                reasons.append("call does not end inside the caller's wait")
            if c == 0 and (x["serverEndNs"] - x["serverStartNs"]) / 1e6 < meta["s10UnaryMs"]:
                reasons.append("unary handling shorter than configured")
            if c > 0:
                mm = msgs[lrs].get(c)
                if not mm or mm["n"] != meta["s10Messages"] or len(mm.get("sendNs", [])) != meta["s10Messages"]:
                    reasons.append("stream did not deliver every message")
                elif any(TRANSPORT.match(th) for th in mm["deliverThread"]):
                    reasons.append("listener ran on a transport thread")
            for rs in reasons:
                bad_truth[rs] += 1
            ok = ok and not reasons
        if ok:
            ends = sorted(((info[c]["end"], c) for c in (1, 2, 3, 4)), reverse=True)
            longest, margin = ends[0][1], ends[0][0] - ends[1][0]
            if margin < 2.0:
                bad_truth["longest stream not unique by 2 ms"] += 1
                ok = False
        else:
            longest, margin = None, 0.0
        dur = rel(r["rootEndNs"])
        tail = (rel(r["rootTailStartNs"]), rel(r["rootTailEndNs"]))
        if ok and tail[1] - tail[0] < meta["s10TailMs"]:
            bad_truth["tail shorter than configured"] += 1
            ok = False
        uw = union(win.values())
        T[lrs] = {"ok": ok, "dur": dur, "win": win, "info": info, "longest": longest, "margin": margin,
                  "remoteUnion": uw, "local": complement(uw, 0.0, dur), "tail": tail}
    tv = [x for x in T.values() if x["ok"]]
    out.append("   truth medians (ms from root start): unary W {:.2f}, streams W union {:.2f}, longest-stream margin {:.2f}, "
               "local {:.2f}, root {:.2f}; unary server handling {:.2f}; completion threads {}".format(
                   med([x["win"][0][1] - x["win"][0][0] for x in tv]),
                   med([sum(b - a for a, b in union([x["win"][c] for c in (1, 2, 3, 4)])) for x in tv]),
                   med([x["margin"] for x in tv]), med([sum(b - a for a, b in x["local"]) for x in tv]),
                   med([x["dur"] for x in tv]), med([x["info"][0]["srvEnd"] - x["info"][0]["srvStart"] for x in tv]),
                   dict(collections.Counter(re.sub(r"\d+$", "", x["info"][c]["endThread"]) for x in tv for c in x["info"]))))
    frac("grpc S10: truth: 5 calls per request, server handling inside each call, every call ends while the root "
         "waits on it, every stream delivers all messages off the transport threads, a unique longest stream "
         "(harness validity)", len(tv), n, 1.0, f"failures {dict(bad_truth)}")

    # ---- per trace: classify CP segments and tasks
    rows = {}
    for lrs, tr in T.items():
        rt = rep_t.get(lrs)
        if not rt:
            rows[lrs] = None
            continue
        tasks = {x["taskId"]: x for x in rt["tasks"]}
        # call tasks: tasks that name an S10 method; matched to the truth call by interval overlap
        call_task = {}
        for tid, x in tasks.items():
            m = method_of(x, service)
            if m in (unary_m, stream_m) and tid != 1:
                cands = [0] if m == unary_m else [1, 2, 3, 4]
                if tr["ok"]:
                    # most overlap with the truth call; ties (a shorter call inside a longer one) by the closer end
                    best = max(cands, key=lambda c: (inter((x["startMs"], x["endMs"]),
                                                           [(tr["info"][c]["start"], tr["info"][c]["end"])]),
                                                     -abs(x["endMs"] - tr["info"][c]["end"])))
                else:
                    best = cands[0]
                call_task[tid] = (m, best)
        segs = []
        for s in rt["criticalPath"]:
            task = tasks.get(s["taskId"])
            m = method_of(s, service) or method_of(task, service)
            remote = s["kind"] == "REMOTE" or m is not None or (
                s["kind"] == "ACTIVE" and EXTERNAL.match(s.get("taskType") or "") is not None)
            call = None
            if m in (unary_m, stream_m):
                if s["taskId"] in call_task:
                    call = call_task[s["taskId"]][1]
                elif tr["ok"]:
                    cands = [0] if m == unary_m else [1, 2, 3, 4]
                    call = max(cands, key=lambda c: inter((s["startMs"], s["endMs"]), [tr["win"][c]]))
            segs.append({"kind": s["kind"], "taskId": s["taskId"], "taskType": s.get("taskType"), "a": s["startMs"],
                         "b": s["endMs"], "d": s["durationMs"], "remote": remote, "method": m, "call": call})
        root_segs = [g for x in tasks.values() if x["taskId"] == 1 for g in x.get("segments", [])]
        rows[lrs] = {"rt": rt, "tasks": tasks, "callTask": call_task, "segs": segs,
                     "rootTransport": sum(1 for g in root_segs if TRANSPORT.match(g.get("thread") or "")),
                     "rootByPool": collections.Counter(re.sub(r"[-\d]+$", "", g.get("thread") or "") for g in root_segs)}

    present = [l for l in T if rows[l]]
    out.append(f"   CP signatures (top 3): {collections.Counter(sig(rows[l]['rt']['criticalPath'])[:200] for l in present).most_common(3)}")

    # ---- CP structure: root -> unary -> longest stream -> root tail
    k, bad = 0, collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            bad["not in report"] += 1
            continue
        if not tr["ok"]:
            bad["truth invalid"] += 1
            continue
        segs = row["segs"]
        iu = [i for i, g in enumerate(segs) if g["remote"] and g["method"] == unary_m]
        istr = [i for i, g in enumerate(segs) if g["remote"] and g["method"] == stream_m]
        tail = 0.0
        for g in reversed(segs):
            if g["taskId"] == 1 and g["kind"] == "ACTIVE":
                tail += g["d"]
            else:
                break
        reasons = []
        if not segs or segs[0]["taskId"] != 1:
            reasons.append("CP does not start on the root")
        if not iu:
            reasons.append("no remote segment named " + unary_m)
        if not istr:
            reasons.append("no remote segment named " + stream_m)
        elif any(segs[i]["call"] != tr["longest"] for i in istr):
            reasons.append("stream segment not on the longest stream")
        if iu and istr and max(iu) > min(istr):
            reasons.append("unary not before streams")
        if not 15.0 <= tail <= 30.0:
            reasons.append("root tail not 15-30 ms")
        k += not reasons
        for x in reasons:
            bad[x] += 1
    frac("grpc S10: CP = root -> unary call (remote) -> longest streaming call (remote) -> root tail 15-30 ms", k, n, 0.9,
         f"failures {bad.most_common(6)}")

    # ---- unary remote wait ~ truth, named by service/method
    k, got, bad = 0, [], collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row or not tr["ok"]:
            bad["not in report" if not row else "truth invalid"] += 1
            continue
        w = tr["win"][0][1] - tr["win"][0][0]
        u = sum(g["d"] for g in row["segs"] if g["remote"] and g["method"] == unary_m)
        got.append(u)
        ok = 0.9 * w <= u <= w + TOL_MS
        k += ok
        if not ok:
            bad["none" if u == 0 else ("short" if u < 0.9 * w else "long")] += 1
    frac(f"grpc S10: unary remote wait on the CP, named {unary_m}, within [0.9 x, x + {TOL_MS:g} ms] of the truth "
         "outstanding-while-waiting interval x", k, n, 0.9,
         f"CP unary remote median {med(got):.2f} ms vs truth W median "
         f"{med([x['win'][0][1] - x['win'][0][0] for x in tv]):.2f} ms; failures {dict(bad)}")

    # ---- remote never invented
    k, inv_all, rem_all, bad = 0, [], [], collections.Counter()
    any_remote = False
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row or not tr["ok"]:
            bad["not in report" if not row else "truth invalid"] += 1
            continue
        rem = [g for g in row["segs"] if g["remote"]]
        any_remote = any_remote or bool(rem)
        outside = sum(g["d"] - inter((g["a"], g["b"]), tr["remoteUnion"]) for g in rem)
        per_call = collections.defaultdict(float)
        for g in rem:
            if g["call"] is not None:
                per_call[g["call"]] += g["d"]
        over = [c for c, v in per_call.items() if v > tr["win"][c][1] - tr["win"][c][0] + TOL_MS]
        uw = sum(b - a for a, b in tr["remoteUnion"])
        tiers = row["rt"]["tiers"]
        tier_rem = tiers.get("remoteMs", tiers.get("externalMs", 0.0))
        any_remote = any_remote or tier_rem > 0
        inv_all.append(outside)
        rem_all.append(sum(g["d"] for g in rem))
        reasons = []
        if outside > TOL_MS:
            reasons.append("remote CP time outside the truth windows")
        if over:
            reasons.append("a call's remote time exceeds its window")
        if tier_rem > uw + TOL_MS:
            reasons.append("remote/external tier exceeds the truth windows")
        k += not reasons
        for x in reasons:
            bad[x] += 1
    name = (f"grpc S10: no invented remote time (remote CP time outside the truth caller-wait windows <= {TOL_MS:g} ms, "
            f"per call <= its window + {TOL_MS:g} ms, remote/external tier <= the windows' union)")
    if any_remote:
        frac(name, k, n, 1.0, f"remote CP median {med(rem_all):.2f} ms, outside windows median {med(inv_all):.2f} / max "
             f"{max(inv_all) if inv_all else float('nan'):.2f} ms; failures {dict(bad)}")
    else:
        # nothing is classified remote: the claim is untested, not shown
        check(name, False, f"no remote-classified CP time in any trace ({k}/{n} pass vacuously); failures {dict(bad)}",
              "inconclusive")

    # ---- total coverage (remote counted), honest: remote time outside the windows is not counted
    cov, honest = [], []
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            cov.append(0.0)
            honest.append(0.0)
            continue
        rt = row["rt"]
        c = rt["coverage"]
        outside = sum(g["d"] - inter((g["a"], g["b"]), tr["remoteUnion"]) for g in row["segs"] if g["remote"]) \
            if tr["ok"] else 0.0
        cov.append(c)
        honest.append(max(0.0, c - outside / max(rt["cpMs"], 1e-9)))
    check("grpc S10: total coverage (remote counted) >= 0.8, median; remote time outside the truth windows not counted",
          med(honest) >= 0.8,
          f"honest median {med(honest):.3f} (p10 {pct(honest, 0.1):.3f}), analyzer median {med(cov):.3f} "
          f"(p10 {pct(cov, 0.1):.3f}) over {n} traces (missing from the report count as 0)")

    # ---- local-only coverage
    lt, la = [], []
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row or not tr["ok"]:
            lt.append(0.0)
            la.append(0.0)
            continue
        loc = tr["local"]
        tot = sum(b - a for a, b in loc)
        expl = sum(inter((g["a"], g["b"]), loc) for g in row["segs"]
                   if not g["remote"] and g["kind"] in ("ACTIVE", "QUEUE_WAIT", "HANDOFF"))
        lt.append(min(1.0, expl / tot) if tot > 0 else 1.0)
        rt = row["rt"]
        ti = rt["tiers"]
        if "localCoverage" in rt or "localCoverage" in ti:
            la.append(rt.get("localCoverage", ti.get("localCoverage")))
        else:
            rem = ti.get("remoteMs", ti.get("externalMs", 0.0))
            denom = ti["cpMs"] - rem
            la.append((denom - ti["unexplainedWaitMs"] - ti["unattributedMs"]) / denom if denom > 0 else 1.0)
    check("grpc S10: local-only coverage >= 0.8 of local time, median (truth-anchored: explained non-remote CP time "
          "inside the truth local intervals / truth local time; and the analyzer's local-only figure)",
          med(lt) >= 0.8 and med(la) >= 0.8,
          f"truth-anchored median {med(lt):.3f} (p10 {pct(lt, 0.1):.3f}); analyzer local-only median {med(la):.3f} "
          f"(p10 {pct(la, 0.1):.3f}); truth local time median {med([sum(b - a for a, b in x['local']) for x in tv]):.2f} ms")

    # ---- per-call tasks, per-message tasks, transport root segments
    k, hist = 0, collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            hist["not in report"] += 1
            continue
        ms = collections.Counter(m for m, _ in row["callTask"].values())
        hist[(ms.get(unary_m, 0), ms.get(stream_m, 0))] += 1
        k += ms.get(unary_m, 0) == 1 and ms.get(stream_m, 0) == 4
    frac("grpc S10: per-call task count = number of calls (1 task named Unary, 4 named Stream)", k, n, 0.9,
         f"(unary, stream) call tasks per trace {dict(hist.most_common(4))}")

    k, cnt, types = 0, [], collections.Counter()
    for lrs in T:
        row = rows[lrs]
        if not row:
            continue
        mt = [x for tid, x in row["tasks"].items()
              if tid != 1 and tid not in row["callTask"] and (x.get("taskType") or "").startswith("io.grpc.")]
        types.update(short(x["taskType"]) for x in mt)
        cnt.append(len(mt))
        k += len(mt) <= MESSAGE_TASK_BOUND
    frac(f"grpc S10: per-message tasks per trace <= {MESSAGE_TASK_BOUND} (io.grpc.* runnable tasks other than call "
         "tasks)", k, n, 0.9,
         f"median {med(cnt):.0f}, max {max(cnt) if cnt else 0} for {4 * meta['s10Messages'] + 1} messages; types "
         f"{dict(types.most_common(4))}; recorded tasks per trace median "
         f"{med([len(rows[l]['tasks']) for l in present]):.0f}")

    k, rp = 0, collections.Counter()
    for lrs in T:
        row = rows[lrs]
        if not row:
            continue
        rp.update(row["rootByPool"])
        k += row["rootTransport"] == 0
    frac("grpc S10: no root segments on gRPC transport threads (grpc-*-worker/boss-ELG; no user work runs there)",
         k, n, 0.9, f"root segments on transport threads per trace median "
         f"{med([rows[l]['rootTransport'] for l in present]):.0f}; root segments by thread pool (all traces) {dict(rp)}")

    # info: CP time inside the truth remote windows that the analyzer explains as local work (not a check)
    fake_local = [sum(inter((g["a"], g["b"]), T[l]["remoteUnion"]) for g in rows[l]["segs"]
                      if not g["remote"] and g["kind"] in ("ACTIVE", "QUEUE_WAIT", "HANDOFF"))
                  for l in present if T[l]["ok"]]
    out.append(f"   [INFO] explained non-remote CP time inside the truth remote windows per trace: median "
               f"{med(fake_local):.2f} ms, max {max(fake_local) if fake_local else float('nan'):.2f} ms")
    tiers = collections.defaultdict(list)
    for l in present:
        for kk in ("cpMs", "localMs", "externalMs", "queueMs", "unexplainedWaitMs", "unattributedMs"):
            tiers[kk].append(rows[l]["rt"]["tiers"][kk])
    out.append("   analyzer tiers median: " + ", ".join(f"{kk} {med(v):.1f}" for kk, v in tiers.items())
               + f"; truth root median {med([x['dur'] for x in tv]):.1f} ms; report flags "
               f"{dict(collections.Counter(f for l in present for f in rows[l]['rt']['flags']))}")
    return finish(run, out, checks)


def finish(run, out, checks):
    with open(os.path.join(run, "verify-grpc.txt"), "w") as f:
        f.write("\n".join(out) + "\n")
    with open(os.path.join(run, "verify-grpc.json"), "w") as f:
        json.dump({"run": run, "checks": checks}, f, indent=1)
    print("\n".join(out))


if __name__ == "__main__":
    main()
