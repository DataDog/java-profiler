# Copyright 2026, Datadog, Inc.
"""S12 checks. Usage: verify_trunc.py <runDir> complete|truncated   (needs truth.jsonl, report.json, trunc-dump.txt)
complete: the adaptive budget lets the heavy request finish within budget; truncated: the budget runs out and the
anchor tells from when (BUDGET_EXHAUSTED flag plus the truncation tick in the anchor's readyTime)."""
import json, sys

run, expect = sys.argv[1], sys.argv[2]
L = [json.loads(l) for l in open(run + '/truth.jsonl')]
clk = {l['label']: l for l in L if l['type'] == 'clock'}
off = clk['start']['epochNs'] - clk['start']['nanoTime']
reqs = [l for l in L if l['type'] == 'request' and l['phase'] == 'measure' and l['rootEndNs']]
rep = {t['localRootSpanId']: t for t in json.load(open(run + '/report.json'))['traces']}
dump = {}
for line in open(run + '/trunc-dump.txt'):
    p = line.rstrip('\n').split('\t')
    if p[0] == 'TRACE':
        dump[p[1]] = dict(segs=int(p[2]), edges=int(p[3]), forks=int(p[4]), flags=int(p[5]), aStart=int(p[6]), aReady=int(p[7]),
                          aEnd=int(p[8]), maxTask=int(p[9]), tasks=int(p[10]), summaries=[s for s in p[11].split(';') if s])
results = []


def check(name, ok, n, detail=''):
    state = 'PASSED' if n and ok / n >= 0.95 else 'FAILED'
    results.append(state)
    print(f'[{state}] {name}: {ok}/{n} requests {detail}')


have = [r for r in reqs if r['localRootSpanId'] in dump and r['localRootSpanId'] in rep]
print(f'requests in measure window: {len(reqs)}, with dump and report: {len(have)}')
if not have:
    print('[BLOCKED] no request found in both the JFR dump and the analyzer report')
    sys.exit(1)


def events(d): return d['segs'] + d['edges'] + 1


flagged = [r for r in have if dump[r['localRootSpanId']]['flags'] & 4]
big = [r for r in have if events(dump[r['localRootSpanId']]) > 5000]
print(f'events per request: mean {sum(events(dump[r["localRootSpanId"]]) for r in have) / len(have):.0f}, '
      f'min {min(events(dump[r["localRootSpanId"]]) for r in have)}, max {max(events(dump[r["localRootSpanId"]]) for r in have)}; '
      f'anchors flagged BUDGET_EXHAUSTED: {len(flagged)}/{len(have)}')
if expect == 'complete':
    check('request not truncated (anchor has no BUDGET_EXHAUSTED)', len(have) - len(flagged), len(have))
    check('request recorded more than 5000 events', len(big), len(have))
    check('analyzer does not flag the trace BUDGET_EXHAUSTED',
          sum(1 for r in have if 'BUDGET_EXHAUSTED' not in rep[r['localRootSpanId']].get('flags', [])), len(have))
else:
    check('request truncated: anchor carries BUDGET_EXHAUSTED', len(flagged), len(have))
    def partial_ok(r):
        d = dump[r['localRootSpanId']]
        if not d['flags'] & 4:
            return False
        t = d['aReady']
        s, e = r['rootStartNs'] + off, r['rootEndNs'] + off
        return s <= t <= e and t >= r['fanoutStartNs'] + off
    check('partial-from-T: anchor readyTime is a tick inside the request, after its start', sum(1 for r in have if partial_ok(r)), len(have))
    def partial_before_chain_end(r):
        d = dump[r['localRootSpanId']]
        return d['flags'] & 4 and d['aReady'] < r['chainEndNs'] + off - 50_000_000
    check('partial-from-T falls before the last 50 ms of the request (the cut lost its tail)',
          sum(1 for r in have if partial_before_chain_end(r)), len(have))
check('summary child task recorded for the fan-out past the child cap',
      sum(1 for r in have if dump[r['localRootSpanId']]['summaries']), len(have))
def members(d):
    for s in d['summaries']:
        try:
            return int(s.split('|')[1].split(':')[1])
        except Exception:
            return 0
    return 0
check('summary type carries a member count above 100', sum(1 for r in have if members(dump[r['localRootSpanId']]) > 100), len(have),
      f'(median {sorted(members(dump[r["localRootSpanId"]]) for r in have)[len(have) // 2]})')
fan_ok = chain_ok = cp_ok = unattr_ok = 0


def window_share(cp, lo, hi, match):
    """Milliseconds of [lo, hi] (ms from the root start) the critical path spends in tasks whose type matches."""
    return sum(max(0.0, min(s['endMs'], hi) - max(s['startMs'], lo)) for s in cp if match(s.get('taskType') or ''))


for r in have:
    t = rep[r['localRootSpanId']]
    cp = t['criticalPath']
    dur = (r['rootEndNs'] - r['rootStartNs']) / 1e6
    contiguous = bool(cp) and abs(cp[0]['startMs']) < 0.5 and all(abs(cp[i]['startMs'] - cp[i - 1]['endMs']) < 0.01 for i in range(1, len(cp)))
    cp_ok += contiguous and abs(cp[-1]['endMs'] - dur) < 2.0
    unattr_ok += sum(s['durationMs'] for s in cp if s['kind'] == 'UNATTRIBUTED') <= 0.05 * dur
    lo, hi = (r['fanoutStartNs'] - r['rootStartNs']) / 1e6, (r['fanoutEndNs'] - r['rootStartNs']) / 1e6
    fan_ok += window_share(cp, lo, hi, lambda ty: ty.startswith('summary:')) >= 0.5 * (hi - lo)
    lo, hi = (r['chainStartNs'] - r['rootStartNs']) / 1e6, (r['chainEndNs'] - r['rootStartNs']) / 1e6
    chain_ok += window_share(cp, lo, hi, lambda ty: 'S12Link' in ty) >= 0.8 * (hi - lo)
check('critical path is contiguous from root start to root end', cp_ok, len(have))
check('critical path has at most 5% UNATTRIBUTED time', unattr_ok, len(have))
check('critical path spends at least 50% of the fan-out window in the summary task (the straggler is past the cap)', fan_ok, len(have))
if expect == 'complete':
    check('critical path spends at least 80% of the chain window in chain links', chain_ok, len(have))
else:
    print(f'[INFO] chain window share of the critical path in chain links at or above 80%: {chain_ok}/{len(have)} requests (the cut loses the tail)')
    offs = sorted((dump[r['localRootSpanId']]['aReady'] - r['rootStartNs'] - off) / 1e6 for r in have if dump[r['localRootSpanId']]['flags'] & 4)
    durs = sorted((r['rootEndNs'] - r['rootStartNs']) / 1e6 for r in have)
    print(f'[INFO] partial from T: median {offs[len(offs) // 2]:.1f} ms after the root start, of a median request of {durs[len(durs) // 2]:.1f} ms')
print('FAILED' if 'FAILED' in results else 'ALL PASSED', results.count('PASSED'), '/', len(results))
