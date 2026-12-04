# Copyright 2026, Datadog, Inc.
"""S12R checks. Usage: verify_s12r.py <runDir> [label]   (needs truth.jsonl, report.json, sum-dump.txt)
Truth: per request the 100 call windows [startNs, endNs], the root's wait window and the 3 s CPU phase.
CP-level checks read the analyzer's critical path; event-level checks read the agent's summary events (SumDump)."""
import json, sys, statistics as st

run = sys.argv[1]
L = [json.loads(l) for l in open(run + '/truth.jsonl')]
clk = {l['label']: l for l in L if l['type'] == 'clock'}
off = clk['start']['epochNs'] - clk['start']['nanoTime']
reqs = {l['localRootSpanId']: l for l in L if l['type'] == 'request' and l['phase'] == 'measure' and l['rootEndNs']}
calls = {}
for l in L:
    if l['type'] == 's12rcall' and l['phase'] == 'measure':
        calls.setdefault(l['localRootSpanId'], []).append(l)
rep = {int(t['localRootSpanId']): t for t in json.load(open(run + '/report.json'))['traces']}
ev = {}
for line in open(run + '/sum-dump.txt'):
    p = line.rstrip('\n').split('\t')
    if p[0] == 'SUM':
        ev.setdefault(int(p[1]), []).append(dict(id=int(p[2]), flags=int(p[3]), s=int(p[4]), d=int(p[5]), thr=p[6], type=p[7]))
have = [r for k, r in reqs.items() if int(k) in rep and int(k) in calls and len(calls[int(k)]) > 0]
if not have:
    print('[BLOCKED] no measured request found in both the truth and the analyzer report'); sys.exit(1)


def union(iv):
    out = []
    for a, b in sorted(iv):
        if out and a <= out[-1][1]:
            out[-1][1] = max(out[-1][1], b)
        else:
            out.append([a, b])
    return out


def inter(u, a, b):
    return sum(max(0.0, min(y, b) - max(x, a)) for x, y in u)


def outside(u, a, b):
    return (b - a) - inter(u, a, b)


results, rows = [], []


def check(name, ok, n, detail=''):
    state = 'PASSED' if n and ok / n >= 0.95 else 'FAILED'
    results.append(state)
    print(f'[{state}] {name}: {ok}/{n} requests {detail}')


def med(x): return st.median(x) if x else float('nan')


m = {k: [] for k in ['kw_remote', 'kw_active_sum', 'kw_active_root', 'kw_wait', 'kw_queue', 'kw_other', 'rem_out', 'rem_wait', 'u_wait', 'rem_cpu', 'act_cpu', 'cp_err', 'unattr', 'sum_end_err', 'rep_end_err', 'win_out', 'win_cover', 'root_thr',
                     'rem_total', 'n_win', 'n_busy', 'members']}
ok = {k: 0 for k in ['k1', 'k2', 'k3', 'k4', 'k5', 'e1', 'e2', 'e3']}
n_ev = 0
for r in have:
    lrs = int(r['localRootSpanId']); t = rep[lrs]; cs = calls[lrs]
    t0 = r['rootStartNs']; rel = lambda ns: (ns - t0) / 1e6
    U = union([(rel(c['startNs']), rel(c['endNs'])) for c in cs])
    last_end = max(rel(c.get('workEndNs') or c['endNs']) for c in cs)  # the last member run ends when its callback work ends
    wait = (rel(r['rootBlockStartNs']), rel(r['rootBlockEndNs'])); cpu = (rel(r['rootTailStartNs']), rel(r['rootTailEndNs']))
    cp = t['criticalPath']; dur = rel(r['rootEndNs'])
    rem = [(c['startMs'], c['endMs']) for c in cp if c['kind'] == 'REMOTE_WAIT']
    rem_out = sum(outside(U, a, b) for a, b in rem)
    rem_wait = sum(max(0.0, min(b, wait[1]) - max(a, wait[0])) for a, b in rem)
    u_wait = inter(U, *wait)
    rem_cpu = sum(max(0.0, min(b, cpu[1]) - max(a, cpu[0])) for a, b in rem)
    act_cpu = sum(max(0.0, min(c['endMs'], cpu[1]) - max(c['startMs'], cpu[0])) for c in cp if c['kind'] == 'ACTIVE' and c.get('taskId') == 1)
    def clip(c): return max(0.0, min(c['endMs'], wait[1]) - max(c['startMs'], wait[0]))
    kw = {'remote': 0.0, 'active_sum': 0.0, 'active_root': 0.0, 'wait': 0.0, 'queue': 0.0, 'other': 0.0}
    for c in cp:
        x = clip(c)
        if c['kind'] == 'REMOTE_WAIT': kw['remote'] += x
        elif c['kind'] == 'ACTIVE': kw['active_root' if c.get('taskId') == 1 else 'active_sum'] += x
        elif c['kind'] == 'WAIT': kw['wait'] += x
        elif c['kind'] == 'QUEUE_WAIT': kw['queue'] += x
        else: kw['other'] += x
    for k, v in kw.items(): m['kw_' + k].append(v)
    ok['k1'] += rem_out <= 1.0
    ok['k2'] += abs(rem_wait - u_wait) <= max(10.0, 0.05 * u_wait)
    ok['k3'] += act_cpu >= 0.97 * (cpu[1] - cpu[0]) and rem_cpu <= 1.0
    contiguous = bool(cp) and abs(cp[0]['startMs']) < 0.5 and all(abs(cp[i]['startMs'] - cp[i - 1]['endMs']) < 0.01 for i in range(1, len(cp)))
    un = sum(c['durationMs'] for c in cp if c['kind'] == 'UNATTRIBUTED')
    ok['k5'] += contiguous and abs(cp[-1]['endMs'] - dur) < 2.0 and un <= 0.05 * dur
    m['rem_out'].append(rem_out); m['rem_wait'].append(rem_wait); m['u_wait'].append(u_wait); m['rem_cpu'].append(rem_cpu); m['act_cpu'].append(act_cpu)
    m['cp_err'].append(abs(cp[-1]['endMs'] - dur) if cp else float('nan')); m['unattr'].append(un); m['rem_total'].append(sum(b - a for a, b in rem))
    es = ev.get(lrs, [])
    n_ev += bool(es)
    if es:
        ids = {e['id'] for e in es}
        rem_ids = {e['id'] for e in es if ':remote:' in e['type'] or e['type'].startswith('remote:')} or ids
        es = [e for e in es if e['id'] in rem_ids]
        end = max(rel(e['s'] + off + 0) if False else (e['s'] + e['d'] - t0 - off) / 1e6 for e in es)
        m['sum_end_err'].append(end - last_end)
        ok['k4'] += abs(end - last_end) <= 5.0
        wins = [e for e in es if e['flags'] & 8]
        busy = [e for e in es if not e['flags'] & 8]
        W = [((e['s'] - t0 - off) / 1e6, (e['s'] + e['d'] - t0 - off) / 1e6) for e in wins]
        wout = sum(outside(U, a, b) for a, b in W)
        m['win_out'].append(wout); m['n_win'].append(len(wins)); m['n_busy'].append(len(busy))
        wu = union(W)
        m['win_cover'].append(sum(b - a for a, b in wu) / max(1e-9, sum(b - a for a, b in U)))
        ok['e1'] += (len(wins) > 0 and wout <= 1.0)
        onroot = [e for e in es if e['thr'] == r['rootThread']]
        m['root_thr'].append(len(onroot)); ok['e2'] += len(onroot) == 0
        m['members'].append(max((int(e['type'].split(':')[1]) for e in es if e['type'].startswith('summary:')), default=0))
        ok['e3'] += len(wins) > 0 and sum(b - a for a, b in wu) >= 0.5 * sum(b - a for a, b in U)
    for task in t['tasks']:
        if task['taskType'].startswith('summary:'):
            m['rep_end_err'].append(task['endMs'] - last_end)
n = len(have)
print(f'requests: {n} measured with truth+report (root {have[0]["rootThread"]}), requests with summary events in the dump: {n_ev}')
print(f'median per request: REMOTE_WAIT total {med(m["rem_total"]):.1f} ms; outside the call union {med(m["rem_out"]):.2f} ms; in the root wait {med(m["rem_wait"]):.1f} ms vs call union in the wait {med(m["u_wait"]):.1f} ms;'
      f' in the 3 s CPU phase {med(m["rem_cpu"]):.1f} ms; root ACTIVE on the CP in the CPU phase {med(m["act_cpu"]):.1f} ms;'
      f' CP end error {med(m["cp_err"]):.2f} ms; UNATTRIBUTED {med(m["unattr"]):.2f} ms')
if m['sum_end_err']:
    print(f'median summary end (agent events) minus last call end: {med(m["sum_end_err"]):.2f} ms (min {min(m["sum_end_err"]):.1f}, max {max(m["sum_end_err"]):.1f}); '
          f'analyzer summary task end minus last call end: {med(m["rep_end_err"]):.2f} ms')
    print(f'summary events: members (max count in type) {med(m["members"]):.0f}, window events {med(m["n_win"]):.0f}, busy events {med(m["n_busy"]):.0f}, '
          f'window events outside the call union {med(m["win_out"]):.2f} ms, window union / call union {med(m["win_cover"]):.2f}, events on the root thread {med(m["root_thr"]):.0f}')
print('CP in the root wait window, median ms: ' + ', '.join(f'{k} {med(m["kw_" + k]):.1f}' for k in ['remote', 'active_sum', 'active_root', 'wait', 'queue', 'other'])
      + f' (call union in the wait {med(m["u_wait"]):.1f}; ACTIVE on non-root tasks = summary and member work)')
check('K1 no REMOTE_WAIT on the CP outside the union of call windows (<= 1 ms)', ok['k1'], n)
check('K2 REMOTE_WAIT in the root wait ~= call union in the wait (within max(10 ms, 5%))', ok['k2'], n)
check('K3 the 3 s CPU phase is local: >= 97% root ACTIVE on the CP and <= 1 ms REMOTE_WAIT', ok['k3'], n)
check('K4 summary end within 5 ms of the last call end (agent events)', ok['k4'], n)
check('K5 CP contiguous, ends within 2 ms of the root end, UNATTRIBUTED <= 5%', ok['k5'], n)
check('E1 the agent wrote window events and none lies outside the call union (<= 1 ms)', ok['e1'], n)
check('E2 no summary event is on the root thread', ok['e2'], n)
check('E3 the window events cover >= 50% of the call union (64-window cap)', ok['e3'], n)
print('FAILED' if 'FAILED' in results else 'ALL PASSED', results.count('PASSED'), '/', len(results))
