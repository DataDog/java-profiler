# Copyright 2026, Datadog, Inc.
"""Prints the measure window [floor(first measure root start), ceil(last measure root start)) in epoch ms."""
import json, math, sys
L = [json.loads(l) for l in open(sys.argv[1] + '/truth.jsonl')]
clk = {l['label']: l for l in L if l['type'] == 'clock'}
off = clk['start']['epochNs'] - clk['start']['nanoTime']
m = [l for l in L if l['type'] == 'request' and l['phase'] == 'measure']
print(math.floor((min(r['rootStartNs'] for r in m) + off) / 1e6), math.ceil((max(r['rootStartNs'] for r in m) + off) / 1e6))
