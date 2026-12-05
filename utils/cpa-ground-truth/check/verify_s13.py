# Copyright 2026, Datadog, Inc.
"""Checks an S13 / S13V run (a reader parked on a BlockingQueue that another task feeds) at the producer:
the recorded segments and edges of check.json (GtCheck output). Usage: verify_s13.py <runDir>; writes
verify-s13.json and prints [STATE] lines like verify_v2.py.
Per trace: the feeder's put ends the reader's park, so the reader's segment is split around the park (one
gap of the park's size) and one COMPLETE edge feeder -> reader is stamped at the wake, inside the feeder's
segment; the reader's timed poll ends by timeout, so no other edge may enter the reader (no invented edge).
The analyzer's critical path does not follow that edge (it takes a COMPLETE edge to arrive when the producer
task ends, and the feeder runs on after the put): reported as an observation, not scored."""
import collections, json, os, sys

NEED = 0.9
PARK_MS = (20.0, 45.0)  # the reader parks ~30 ms: the feeder spins 40 ms, the reader 10 ms before its take
EDGE_TOL_MS = 1.0


def main():
    run = sys.argv[1]
    chk = json.load(open(os.path.join(run, "check.json")))
    rep = json.load(open(os.path.join(run, "report.json")))
    checks, out = [], []

    def check(name, ok, evidence, state=None):
        st = state or ("passed" if ok else "failed")
        checks.append({"name": name, "state": st, "evidence": evidence})
        out.append(f"[{st.upper()}] {name}: {evidence}")

    for sc in ("S13", "S13V"):
        ts = [t for t in chk["traces"] if t["scenario"] == sc]
        if not ts:
            continue
        n = len(ts)
        linked = split = clean = inside = 0
        gaps, extra = [], collections.Counter()
        for t in ts:
            ty = {s["taskId"]: s["type"].split("$")[-1] for s in t["segments"]}
            rd = [i for i, v in ty.items() if v.endswith("Reader")]
            fd = [i for i, v in ty.items() if v.endswith("Feeder")]
            if len(rd) != 1 or len(fd) != 1:
                continue
            rd, fd = rd[0], fd[0]
            into = [e for e in t["edges"] if e["to"] == rd and e["kind"] != "FORK"]
            feed = [e for e in into if e["from"] == fd and e["kind"] == "COMPLETE"]
            linked += len(feed) == 1
            clean += len(into) == 1 and len(feed) == 1
            for e in into:
                if e not in feed:
                    extra[(ty.get(e["from"], e["from"]), e["kind"])] += 1
            segs = sorted((s for s in t["segments"] if s["taskId"] == rd and not s["anchor"]), key=lambda s: s["startMs"])
            if len(feed) == 1 and len(segs) >= 2:
                at = feed[0]["tMs"]
                # the segment that opens at the wake, and the gap before it (a virtual thread has one more
                # segment per unmount, so the timed poll's park adds a later gap)
                nxt = [i for i in range(1, len(segs)) if abs(segs[i]["startMs"] - at) <= EDGE_TOL_MS]
                if nxt:
                    i = nxt[0]
                    gap = segs[i]["startMs"] - segs[i - 1]["endMs"]
                    gaps.append(gap)
                    split += PARK_MS[0] <= gap <= PARK_MS[1]
                    fs = [s for s in t["segments"] if s["taskId"] == fd and not s["anchor"]]
                    inside += any(s["startMs"] <= at <= s["endMs"] for s in fs)
        gaps.sort()
        med = gaps[len(gaps) // 2] if gaps else None
        check(f"{sc}: the reader's park is linked to the feeder (one COMPLETE edge feeder -> reader)", n > 0 and linked >= NEED * n,
              f"{linked}/{n} traces")
        check(f"{sc}: no invented edge into the reader (the timed poll that times out gets none)", n > 0 and clean >= NEED * n,
              f"{clean}/{n} traces have exactly the feeder edge and no other non-FORK edge; others {dict(extra)}")
        check(f"{sc}: the reader's segment is split around the park (gap before the wake {PARK_MS[0]:.0f}-{PARK_MS[1]:.0f} ms)",
              n > 0 and split >= NEED * n, f"{split}/{n} traces; median gap {med if med is None else round(med, 1)} ms")
        check(f"{sc}: the edge is stamped at the wake (within {EDGE_TOL_MS:.0f} ms of the reader's second segment) inside the feeder's segment",
              n > 0 and inside >= NEED * n, f"{inside}/{n} traces")
        ep = "gt." + sc.lower()
        rts = [t for t in rep["traces"] if t["endpoint"] == ep]
        out.append(f"[INFO] {sc} analyzer: critical path ACTIVE ms of reader/feeder, median over {len(rts)} traces: "
                   + str(collections.Counter(
                       (round(sum(c["durationMs"] for c in t["criticalPath"] if c["kind"] == "ACTIVE" and c["taskType"].split("$")[-1].endswith("Reader")) / 10) * 10,
                        round(sum(c["durationMs"] for c in t["criticalPath"] if c["kind"] == "ACTIVE" and c["taskType"].split("$")[-1].endswith("Feeder")) / 10) * 10)
                       for t in rts).most_common(3)))
    json.dump({"checks": checks}, open(os.path.join(run, "verify-s13.json"), "w"), indent=1)
    open(os.path.join(run, "verify-s13.txt"), "w").write("\n".join(out) + "\n")
    print("\n".join(out))


main()
