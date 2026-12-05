# Copyright 2026, Datadog, Inc.
"""S11 (plain Netty 4.1 HTTP client and server) checks, named "netty S11: ...", from the report.json of the CPA
analyzer or backend runner and truth.jsonl.

Usage: python3 -I verify_netty.py <runDir>   Writes <runDir>/verify-netty.txt and verify-netty.json.

Truth (GroundTruthNetty), per request, pattern a: one 50 ms call joined by the root, then a tail; b: 4 concurrent
calls (20/30/40/60 ms) on 4 channels joined by allOf, then a tail; c: 3 sequential 30 ms calls on one keep-alive
channel; d: pattern a with the root on a virtual thread and the server work on virtual threads. The remote-wait
window of call c is W_c = [max(call start, caller wait start), min(response, caller wait end)], the time the call is
outstanding while the root waits on it. Truth local time = [root start, root end] minus the union of the W_c.
Report times are relative to the recorded root start, truth times relative to the truth root start (both are taken
next to the span start), compared with TOL_MS.

A CP segment counts as remote when its kind is REMOTE, when its taskType starts with "remote:", or when it is ACTIVE
on a task type the analyzer classes as external (Options.externalTaskType). Call tasks are the tasks whose taskType
starts with "remote:http:"; each is matched to the truth call with the closest start and end.
The server roots are the report traces whose localRootSpanId equals the span id seen on the server event loop
(assumption: the analyzer groups by local root, and the server span is its own local root; if no truth server span
id is in the report, the server check is inconclusive).
"""
import collections
import json
import os
import re
import statistics
import sys

TOL_MS = 1.0  # cross-thread / recorded-vs-truth root start skew
# the analyzer's default Options.externalTaskType
EXTERNAL = re.compile(r"(?i).*\b(rpc|http|grpc|jdbc|sql|redis|kafka|s3|client|external)\b.*")
CLIENT_EL = re.compile(r"^s11-cli-el-")
SERVER_EL = re.compile(r"^s11-srv-el-")
SERVER_EXEC = re.compile(r"^(s11-srv-exec-|s11-srv-vt-|VT|ForkJoinPool)")
U64 = (1 << 64) - 1
PREFIX = "netty S11: "


def load(p):
    with open(p) as f:
        return json.load(f)


def med(v):
    return statistics.median(v) if v else float("nan")


def pct(v, q):
    v = sorted(v)
    return v[min(len(v) - 1, int(q * len(v)))] if v else float("nan")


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


def is_call_task(x):
    return (x.get("taskType") or "").startswith("remote:http:")


def main():
    run = sys.argv[1]
    lines = [json.loads(l) for l in open(os.path.join(run, "truth.jsonl"))]
    meta = next(l for l in lines if l["type"] == "meta")
    expect_name = "remote:http:GET " + meta["s11Host"]
    expect_calls = {"a": 1, "b": len(meta["s11FanMs"].split(",")), "c": meta["s11KeepAliveCalls"], "d": 1}
    reqs, sreq, calls = {}, {}, collections.defaultdict(dict)
    for l in lines:
        if l.get("scenario") != "S11" or l.get("phase") != "measure":
            continue
        lrs = str(int(l["localRootSpanId"]) & U64)
        if l["type"] == "request":
            reqs[lrs] = l
        elif l["type"] == "s11req":
            sreq[lrs] = l
        elif l["type"] == "s11call":
            calls[lrs][l["call"]] = l
    out, checks = [], []

    def check(name, ok, evidence, state=None):
        st = state or ("passed" if ok else "failed")
        checks.append({"name": PREFIX + name, "state": st, "evidence": evidence})
        out.append(f"[{st.upper()}] {PREFIX}{name}: {evidence}")

    def frac(name, k, n, need, evidence):
        if n == 0:
            check(name, False, "no data: " + evidence, "inconclusive")
        else:
            check(name, k >= need * n, f"{k}/{n} ({k / n:.1%}, need {need:.0%}); {evidence}")

    n = len(reqs)
    pats = {l: sreq[l]["pattern"] for l in reqs if l in sreq}
    n_by = collections.Counter(pats.values())
    rp = os.path.join(run, "report.json")
    if not os.path.exists(rp):
        check("report.json present", False, f"{rp} missing (the analyzer did not produce a report)", "blocked")
        return finish(run, out, checks)
    rep = load(rp)
    rep_t = {t["localRootSpanId"]: t for t in rep["traces"]}
    out.append(f"run {run}: {n} S11 measure requests {dict(n_by)}, {sum(1 for x in reqs if x in rep_t)} client roots in the "
               f"report ({len(rep_t)} traces in all); java {meta.get('java')}, netty {meta.get('nettyVersion')}, "
               f"host {meta['s11Host']}")
    if n == 0:
        check("measure requests present", False, "no S11 measure requests in truth.jsonl", "inconclusive")
        return finish(run, out, checks)

    # ---- truth per request (ms from the truth root start)
    T = {}
    bad_truth = collections.Counter()
    for lrs, r in reqs.items():
        t0 = r["rootStartNs"]
        pat = pats.get(lrs)
        cs = calls[lrs]
        reasons = []
        if pat is None:
            reasons.append("no s11req line")
            T[lrs] = {"ok": False, "pat": "?", "dur": 0.0, "win": {}, "info": {}, "longest": None, "local": [],
                      "remoteUnion": [], "tailMs": 0.0}
            bad_truth["no s11req line"] += 1
            continue

        def rel(ns):
            return (ns - t0) / 1e6
        if set(cs) != set(range(expect_calls[pat])):
            reasons.append(f"calls {sorted(cs)} != {expect_calls[pat]}")
        win, info = {}, {}
        for c, x in cs.items():
            w0, w1 = rel(max(x["startNs"], x["waitStartNs"])), rel(min(x["respNs"], x["waitEndNs"]))
            win[c] = (w0, max(w0, w1))
            info[c] = {"start": rel(x["startNs"]), "resp": rel(x["respNs"]), "done": rel(x["completedNs"]),
                       "srvStart": rel(x["serverStartNs"]), "srvEnd": rel(x["serverEndNs"]),
                       "channel": x["channel"], "nth": x["nthOnChannel"]}
            if not x["serverOk"]:
                reasons.append("server truth missing")
            elif not (x["startNs"] <= x["serverStartNs"] <= x["serverEndNs"] <= x["respNs"]):
                reasons.append("server interval not inside the client call")
            elif (x["serverEndNs"] - x["serverStartNs"]) / 1e6 < x["serverMs"]:
                reasons.append("server handling shorter than configured")
            if x["status"] != 200:
                reasons.append("response status != 200")
            if not (x["waitStartNs"] <= x["respNs"] <= x["waitEndNs"]):
                reasons.append("call does not end inside the caller's wait")
            if not CLIENT_EL.match(x["respThread"] or ""):
                reasons.append("response not delivered on a client event loop")
            if x["serverOk"] and not SERVER_EL.match(x["serverElThread"] or ""):
                reasons.append("server decode not on a server event loop")
            if x["serverOk"] and not (x["serverExecThread"] or "").startswith(
                    "s11-srv-vt-" if x["exec"] == "vt" else "s11-srv-exec-"):
                reasons.append("server work not on the configured executor")
        longest = None
        if pat == "b" and not reasons:
            ends = sorted(((info[c]["resp"], c) for c in info), reverse=True)
            longest = ends[0][1]
            if ends[0][0] - ends[1][0] < 2.0:
                reasons.append("longest call not unique by 2 ms")
            if len({info[c]["channel"] for c in info}) != len(info):
                reasons.append("fan-out calls share a channel")
        if pat == "c" and not reasons:
            ks = [info[c] for c in sorted(info)]
            if len({k["channel"] for k in ks}) != 1 or [k["nth"] for k in ks] != list(range(len(ks))):
                reasons.append("keep-alive calls not on one channel in order")
            if any(ks[i]["resp"] > ks[i + 1]["start"] for i in range(len(ks) - 1)):
                reasons.append("keep-alive calls overlap")
        if pat == "d" and not reasons and not sreq[lrs]["rootVirtual"]:
            reasons.append("d root not virtual")
        dur = rel(r["rootEndNs"])
        tail_cfg = float(sreq[lrs]["tailMs"])
        if not reasons and rel(r["rootTailEndNs"]) - rel(r["rootTailStartNs"]) < tail_cfg:
            reasons.append("tail shorter than configured")
        for rs in set(reasons):
            bad_truth[rs] += 1
        uw = union(win.values())
        T[lrs] = {"ok": not reasons, "pat": pat, "dur": dur, "win": win, "info": info, "longest": longest,
                  "remoteUnion": uw, "local": complement(uw, 0.0, dur), "tailMs": tail_cfg,
                  "tail": (rel(r["rootTailStartNs"]), rel(r["rootTailEndNs"])), "cs": cs}
    tv = [x for x in T.values() if x["ok"]]
    out.append("   truth medians (ms from root start) over valid requests: " + "; ".join(
        f"{p}: W {med([sum(b - a for a, b in x['win'].values()) for x in tv if x['pat'] == p]):.1f}, "
        f"root {med([x['dur'] for x in tv if x['pat'] == p]):.1f}" for p in sorted(n_by)))
    frac("truth: expected calls per request, server handling inside each call and long enough, 200 responses, every call "
         "ends while the root waits on it, responses on client event loops, server decode on server event loops, "
         "server work on the configured executor, b: unique longest call by 2 ms on distinct channels, c: sequential "
         "calls on one channel, d: virtual root (harness validity)", len(tv), n, 1.0, f"failures {dict(bad_truth)}")
    span_known = sum(1 for l in reqs for c in calls[l].values() if c["serverElSpanId"] not in ("0", ""))
    out.append(f"   [INFO] server span id seen on the server event loop for {span_known}/"
               f"{sum(len(calls[l]) for l in reqs)} calls (0 = no active span there)")

    # ---- per trace: classify tasks and CP segments
    rows = {}
    for lrs, tr in T.items():
        rt = rep_t.get(lrs)
        if not rt:
            rows[lrs] = None
            continue
        tasks = {x["taskId"]: x for x in rt["tasks"]}
        call_task = {}
        for tid, x in tasks.items():
            if is_call_task(x) and tid != 1 and tr["ok"]:
                # a call task's recorded start is its first on-CPU segment (the response delivery), not the issue
                # time, so only its end (just after the response) identifies the call
                call_task[tid] = min(tr["info"], key=lambda c: abs(x["endMs"] - tr["info"][c]["resp"]))
            elif is_call_task(x) and tid != 1:
                call_task[tid] = 0
        segs = []
        for s in rt["criticalPath"]:
            tt = s.get("taskType") or ""
            # the forked write task is named after the request class (io.netty...http...): local work, not remote
            remote = s["kind"] == "REMOTE" or tt.startswith("remote:")
            call = call_task.get(s["taskId"])
            if call is None and remote and tt.startswith("remote:http:") and tr["ok"]:
                call = max(tr["win"], key=lambda c: inter((s["startMs"], s["endMs"]), [tr["win"][c]]))
            segs.append({"kind": s["kind"], "taskId": s["taskId"], "taskType": tt, "a": s["startMs"], "b": s["endMs"],
                         "d": s["durationMs"], "remote": remote, "call": call})
        root = tasks.get(1)
        root_segs = root.get("segments", []) if root else []
        rows[lrs] = {"rt": rt, "tasks": tasks, "callTask": call_task, "segs": segs,
                     "rootCli": sum(1 for g in root_segs if CLIENT_EL.match(g.get("thread") or "")),
                     "rootByPool": collections.Counter(re.sub(r"[-\d]+$", "", g.get("thread") or "") for g in root_segs)}
    present = [l for l in T if rows[l]]
    sig = collections.Counter(" -> ".join(f"{c['kind']}:{(c.get('taskType') or '').split('$')[-1]}"
                                          for c in rows[l]["rt"]["criticalPath"])[:220] for l in present)
    out.append(f"   CP signatures (top 3): {sig.most_common(3)}")
    per = {k: {} for k in ("c2", "c3", "c4", "c5", "c6", "c7", "c8")}  # request -> bool, for the VT check

    def tally(key, lrs, ok):
        per[key][lrs] = ok
        return ok

    # ---- 2: one task per HTTP call
    k, hist = 0, collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            hist[(tr["pat"], "not in report")] += 1
            continue
        hist[(tr["pat"], len(row["callTask"]))] += 1
        k += tally("c2", lrs, len(row["callTask"]) == expect_calls.get(tr["pat"], -1))
    frac("one remote:http:* call task per HTTP call (a 1, b 4, c 3, d 1)", k, n, 0.9,
         f"(pattern, call tasks per trace) {dict(sorted(hist.items(), key=str))}")

    # ---- 3: call names
    k, names = 0, collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            continue
        nm = [x["taskType"] for x in row["tasks"].values() if (x.get("taskType") or "").startswith("remote:")]
        names.update(nm)
        k += tally("c3", lrs, bool(nm) and all(x == expect_name for x in nm))
    frac(f"call tasks are named '{expect_name}'", k, n, 0.9, f"remote:* task names {dict(names.most_common(4))}")

    # ---- 4: no root segments on client event loops
    k, rpool = 0, collections.Counter()
    for lrs in T:
        row = rows[lrs]
        if not row:
            continue
        rpool.update(row["rootByPool"])
        k += tally("c4", lrs, row["rootCli"] == 0)
    cli = [rows[l]["rootCli"] for l in present]
    check("no root segments on s11-cli-el-* threads (client event loops run call work, not the root)",
          k >= 0.9 * n and med(cli) == 0,
          f"{k}/{n} ({k / n:.1%}, need 90%) and per-trace median {med(cli):.0f} (need 0); max {max(cli) if cli else 0}; "
          f"root segments by thread pool (all traces) {dict(rpool)}")

    # ---- 5: CP shape
    k, bad = 0, collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            bad["not in report"] += 1
            continue
        if not tr["ok"]:
            bad["truth invalid"] += 1
            continue
        segs, pat = row["segs"], tr["pat"]
        rem = [g for g in segs if g["remote"]]
        tail = 0.0
        for g in reversed(segs):
            if g["taskId"] == 1 and g["kind"] == "ACTIVE":
                tail += g["d"]
            else:
                break
        reasons = []
        if not segs or segs[0]["taskId"] != 1:
            reasons.append("CP does not start on the root")
        if not rem:
            reasons.append("no remote segment")
        seq = [g["call"] for i, g in enumerate(rem) if i == 0 or rem[i - 1]["call"] != g["call"]]
        if rem and pat in ("a", "d") and seq != [0]:
            reasons.append(f"remote segments not on the one call ({seq})")
        if rem and pat == "b" and seq != [tr["longest"]]:
            reasons.append(f"remote segments not on the longest call only ({seq}, longest {tr['longest']})")
        if rem and pat == "c" and seq != list(range(expect_calls["c"])):
            reasons.append(f"remote segments not the 3 calls in order ({seq})")
        if not 0.8 * tr["tailMs"] <= tail <= tr["tailMs"] + 15.0:
            reasons.append(f"root tail {tail:.0f} ms not in [{0.8 * tr['tailMs']:.0f}, {tr['tailMs'] + 15:.0f}]")
        k += tally("c5", lrs, not reasons)
        for x in reasons:
            bad[re.sub(r"\(.*|\d+ ms.*", "", x)] += 1
    frac("CP shape: a/c/d root -> call(s) (remote, in order) -> root tail; b root -> longest call (remote) -> tail",
         k, n, 0.9, f"failures {bad.most_common(6)}")

    # ---- 6: remote wait ~ truth, on the CP calls
    k, got, tw, bad = 0, [], [], collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row or not tr["ok"]:
            bad["not in report" if not row else "truth invalid"] += 1
            continue
        want = {"a": [0], "d": [0], "b": [tr["longest"]], "c": [0, 1, 2]}[tr["pat"]]
        reasons = []
        for c in want:
            w = tr["win"][c][1] - tr["win"][c][0]
            u = sum(g["d"] for g in row["segs"] if g["remote"] and g["call"] == c)
            got.append(u)
            tw.append(w)
            if not 0.9 * w <= u <= w + TOL_MS:
                reasons.append("none" if u == 0 else ("short" if u < 0.9 * w else "long"))
        k += tally("c6", lrs, not reasons)
        for x in set(reasons):
            bad[x] += 1
    frac(f"remote wait on the CP for the critical call(s) within [0.9 x, x + {TOL_MS:g} ms] of the truth "
         "outstanding-while-waiting interval x", k, n, 0.9,
         f"CP remote median {med(got):.2f} ms vs truth W median {med(tw):.2f} ms; failures {dict(bad)}")

    # ---- 7: no invented remote time
    k, inv_all, rem_all, ov, bad = 0, [], [], [], collections.Counter()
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
        tiers = row["rt"]["tiers"]
        tier_rem = tiers.get("remoteMs", tiers.get("externalMs", 0.0))
        any_remote = any_remote or tier_rem > 0
        ov.append(tiers.get("remoteOverlapMs", float("nan")))
        inv_all.append(outside)
        rem_all.append(sum(g["d"] for g in rem))
        reasons = []
        if outside > TOL_MS:
            reasons.append("remote CP time outside the truth windows")
        if over:
            reasons.append("a call's remote time exceeds its window")
        if tier_rem > sum(b - a for a, b in tr["remoteUnion"]) + TOL_MS:
            reasons.append("remote/external tier exceeds the truth windows")
        k += tally("c7", lrs, not reasons)
        for x in reasons:
            bad[x] += 1
    name = (f"no invented remote time (remote CP time outside the truth caller-wait windows <= {TOL_MS:g} ms, per call "
            f"<= its window + {TOL_MS:g} ms, remote/external tier <= the windows' union)")
    if any_remote:
        frac(name, k, n, 1.0, f"remote CP median {med(rem_all):.2f} ms, outside windows median {med(inv_all):.2f} / max "
             f"{max(inv_all) if inv_all else float('nan'):.2f} ms; remoteOverlapMs median {med([x for x in ov if x == x]):.2f}; "
             f"failures {dict(bad)}")
    else:
        check(name, False, f"no remote-classified CP time in any trace ({k}/{n} pass vacuously); failures {dict(bad)}",
              "inconclusive")

    # ---- 8: completion edges
    k, bad, kinds = 0, collections.Counter(), collections.Counter()
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            bad["not in report"] += 1
            continue
        edges = row["rt"]["edges"]
        kinds.update(e["kind"] for e in edges)
        reasons = []
        if len(row["callTask"]) != expect_calls.get(tr["pat"], -1):
            reasons.append("call task count")
        for t in row["callTask"]:
            # b joins the 4 calls with allOf, which the agent models as JOIN_AND edges from the calls into the root
            comp = [e for e in edges if e["from"] == t and (e["kind"] == "COMPLETE" or (
                tr["pat"] == "b" and e["kind"] in ("JOIN_AND", "JOIN_OR")))]
            if not comp:
                reasons.append("call without a COMPLETE edge")
            elif tr["pat"] != "b" and not any(e["to"] == 1 for e in comp):
                reasons.append("COMPLETE edge not into the root")
        if any(e["from"] == 0 and e["kind"] in ("COMPLETE", "JOIN_AND", "JOIN_OR") for e in edges):
            reasons.append("join/complete edge from task 0")
        k += tally("c8", lrs, not reasons)
        for x in set(reasons):
            bad[x] += 1
    frac("one COMPLETE call -> joiner edge per call (a/c/d into the root, b into any joiner), no join edge from task 0",
         k, n, 0.9, f"edge kinds (all traces) {dict(kinds)}; failures {dict(bad)}")

    # ---- 9: keep-alive
    k, nc, bad = 0, 0, collections.Counter()
    for lrs, tr in T.items():
        if tr["pat"] != "c":
            continue
        nc += 1
        row = rows[lrs]
        if not row or not tr["ok"]:
            bad["not in report" if not row else "truth invalid"] += 1
            continue
        reasons = []
        mapped = collections.Counter(row["callTask"].values())
        if len(row["callTask"]) != expect_calls["c"] or any(v > 1 for v in mapped.values()):
            reasons.append("not 3 distinct call tasks")
        for t, c in row["callTask"].items():
            segs = row["tasks"][t].get("segments", [])
            lo, hi = tr["info"][c]["start"] - TOL_MS, tr["info"][c]["done"] + TOL_MS
            if not segs:
                reasons.append("call task without delivery segments")
            elif any(g["startMs"] < lo or g["endMs"] > hi for g in segs):
                reasons.append("delivery segment outside its own call's truth window")
        k += not reasons
        for x in set(reasons):
            bad[x] += 1
    frac("keep-alive (c): 3 distinct call tasks, every delivery segment of a task inside its own call's truth window",
         k, nc, 0.9, f"failures {dict(bad)}")

    # ---- 10: server roots
    srv = []  # (lrs of the client request, call, server span id)
    for lrs in T:
        for c in calls[lrs].values():
            if c["serverElSpanId"] not in ("0", ""):
                srv.append((lrs, c))
    found = [(lrs, c) for lrs, c in srv if c["serverElSpanId"] in rep_t]
    k, covs, bad = 0, [], collections.Counter()
    for lrs, c in found:
        rt = rep_t[c["serverElSpanId"]]
        tasks = {x["taskId"]: x for x in rt["tasks"]}
        on_el = [x for x in tasks.values() if any(SERVER_EL.match(g.get("thread") or "") for g in x.get("segments", []))]
        execs = {tid for tid, x in tasks.items() if tid != 1 and x.get("segments") and all(
            SERVER_EXEC.match(g.get("thread") or "") for g in x["segments"])}
        reasons = []
        if not on_el:
            reasons.append("no server event-loop segment on the server root")
        if not any(e["kind"] == "FORK" and e["from"] == 1 and e["to"] in execs for e in rt["edges"]):
            reasons.append("no FORK root -> executor task")
        if not any(e["kind"] == "FORK" and e["from"] in execs and any(
                SERVER_EL.match(g.get("thread") or "") for g in tasks.get(e["to"], {}).get("segments", []))
                   for e in rt["edges"]):
            reasons.append("no FORK executor task -> response write on a server event loop")
        covs.append(rt["coverage"])
        k += not reasons
        for x in reasons:
            bad[x] += 1
    cli_on_srv = sum(1 for l in present for x in rows[l]["tasks"].values()
                     if any(SERVER_EL.match(g.get("thread") or "") for g in x.get("segments", [])))
    other = [t for t in rep["traces"] if t["localRootSpanId"] not in {c["serverElSpanId"] for _, c in srv}
             and t["localRootSpanId"] not in reqs]
    if not srv:
        check("server roots: event-loop decode/handler on the server root, FORK root -> executor task, response write a "
              "FORK from the executor task", False,
              "no truth server span id (CorrelationIdentifier saw no active span on the server event loop)", "inconclusive")
    elif not found:
        check("server roots: event-loop decode/handler on the server root, FORK root -> executor task, response write a "
              "FORK from the executor task", False,
              f"0/{len(srv)} truth server span ids are local roots in the report ({len(rep_t)} traces; the analyzer may "
              "group by trace id, or the CPA budget skipped the server roots)", "inconclusive")
    else:
        passed = k >= 0.9 * len(found) and med(covs) >= 0.8 and cli_on_srv == 0
        check("server roots: event-loop decode/handler on the server root, FORK root -> executor task, response write a "
              "FORK from the executor task; server CP coverage median >= 0.8; no client-root task on a server event loop",
              passed, f"{k}/{len(found)} ({k / len(found):.1%}, need 90%) server roots found of {len(srv)} calls; server CP "
              f"coverage median {med(covs):.3f} (p10 {pct(covs, 0.1):.3f}); client-root tasks with segments on server "
              f"event loops {cli_on_srv}; failures {dict(bad)}")
    out.append(f"   [INFO] traces in the report that are neither client roots nor truth server roots: {len(other)}")

    # ---- 11: total coverage with remote counted, honest
    cov, honest = [], []
    for lrs, tr in T.items():
        row = rows[lrs]
        if not row:
            cov.append(0.0)
            honest.append(0.0)
            continue
        rt = row["rt"]
        outside = sum(g["d"] - inter((g["a"], g["b"]), tr["remoteUnion"]) for g in row["segs"] if g["remote"]) \
            if tr["ok"] else 0.0
        cov.append(rt["coverage"])
        honest.append(max(0.0, rt["coverage"] - outside / max(rt["cpMs"], 1e-9)))
    bp = {p: med([h for h, l in zip(honest, T) if T[l]["pat"] == p]) for p in sorted(n_by)}
    check("total coverage (remote counted) >= 0.8, median; remote time outside the truth windows not counted",
          med(honest) >= 0.8,
          f"honest median {med(honest):.3f} (p10 {pct(honest, 0.1):.3f}), analyzer median {med(cov):.3f} "
          f"(p10 {pct(cov, 0.1):.3f}) over {n} traces (missing from the report count as 0); honest median by pattern "
          f"{ {p: round(v, 3) for p, v in bp.items()} }")

    # ---- 12: local-only coverage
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
    check("local-only coverage >= 0.8 of local time, median (truth-anchored: explained non-remote CP time inside the "
          "truth local intervals / truth local time; and the analyzer's local-only figure)",
          med(lt) >= 0.8 and med(la) >= 0.8,
          f"truth-anchored median {med(lt):.3f} (p10 {pct(lt, 0.1):.3f}); analyzer local-only median {med(la):.3f} "
          f"(p10 {pct(la, 0.1):.3f}); truth local time median {med([sum(b - a for a, b in x['local']) for x in tv]):.2f} ms")

    # ---- 13: budget
    flagged, ev = collections.Counter(), collections.defaultdict(list)
    for lrs in present:
        for f in rows[lrs]["rt"].get("flags", []):
            flagged[f] += 1
        rt = rows[lrs]["rt"]
        ev[T[lrs]["pat"]].append(len(rt["edges"]) + sum(len(x.get("segments", [])) for x in rt["tasks"]))
    oob = {f: v for f, v in flagged.items() if "budget" in f.lower()}
    check("no out-of-budget client roots", not oob and len(present) > 0,
          f"flags {dict(flagged)}; budget flags {oob}; edges+segments per root median by pattern "
          f"{ {p: med(v) for p, v in sorted(ev.items())} }; {len(present)}/{n} client roots in the report",
          None if present else "inconclusive")

    # ---- 14: VT
    d = [l for l, tr in T.items() if tr["pat"] == "d"]
    k = sum(1 for l in d if all(per[c].get(l) for c in ("c2", "c4", "c6", "c8")))
    frac("VT (pattern d, java " + str(meta.get("java")) + "): one call task, no root segment on client event loops, remote "
         "wait within bounds and the COMPLETE edge into the VT root", k, len(d), 0.9,
         "per check pass counts " + str({c: sum(1 for l in d if per[c].get(l)) for c in ("c2", "c4", "c6", "c8")}))

    # ---- info: tiers
    tiers = collections.defaultdict(list)
    for l in present:
        for kk in ("cpMs", "localMs", "externalMs", "queueMs", "unexplainedWaitMs", "unattributedMs"):
            if kk in rows[l]["rt"]["tiers"]:
                tiers[kk].append(rows[l]["rt"]["tiers"][kk])
    out.append("   analyzer tiers median: " + ", ".join(f"{kk} {med(v):.1f}" for kk, v in tiers.items())
               + f"; truth root median {med([x['dur'] for x in tv]):.1f} ms")
    return finish(run, out, checks)


def finish(run, out, checks):
    with open(os.path.join(run, "verify-netty.txt"), "w") as f:
        f.write("\n".join(out) + "\n")
    with open(os.path.join(run, "verify-netty.json"), "w") as f:
        json.dump({"run": run, "checks": checks}, f, indent=1)
    print("\n".join(out))


if __name__ == "__main__":
    main()
