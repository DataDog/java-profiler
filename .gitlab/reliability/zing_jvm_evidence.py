# Copyright 2026, Datadog, Inc.

"""Forward allowlisted workload markers and gather bounded JVM memory accounting."""

import json
import os
from pathlib import Path
import re
import subprocess


GIB = 1024**3
PROBE_THRESHOLDS_B = (0, 11 * GIB // 2, 13 * GIB // 2)
PROBE_CEILING_B = 29 * GIB // 4
NMT_CATEGORIES = frozenset(('Java Heap', 'Class', 'Thread', 'Code', 'GC', 'Compiler', 'Internal',
                            'Other', 'Symbol', 'Native Memory Tracking', 'Arena Chunk', 'Metaspace',
                            'Serviceability', 'Object Monitors', 'Synchronization'))
ANTAGONISTS = frozenset(('thread-churn', 'alloc-storm', 'vthread-churn', 'classloader-churn', 'trace-context',
                         'bounded-pool', 'context-hop', 'consumer-group', 'hidden-class-churn', 'direct-memory',
                         'weakref-wave', 'dump-storm', 'reapply-context-value'))
PULSE_KEYS = ('started', 'elapsed_ms', 'heap_used_B', 'heap_committed_B', 'gc_count', 'direct_B', 'threads',
              'malloc_live_B', 'malloc_heap_B', 'malloc_free_B', 'malloc_unmapped_B', 'malloc_thread_cache_B')
PULSE_SAMPLE = re.compile(r'\[pulse\] cycle=([0-3]) phase=(warmup|baseline|active_start|active_end|idle_start|idle_mid|idle_end|complete)'
                          + ''.join(rf' {key}=(-?\d{{1,19}})' for key in PULSE_KEYS))


def emit(label, fields):
    print(label + ' ' + json.dumps(fields, sort_keys=True, separators=(',', ':')), flush=True)


def marker(line):
    """Return fixed marker names and bounded typed fields, never a raw line."""
    if line.startswith('[chaos] starting duration=PT2M '):
        return {'event': 'main_start', 'requested_s': 120}
    if line == '[chaos] completed cleanly':
        return {'event': 'main_complete'}
    heap = re.fullmatch(r'chaos_heap_MiB=(2048|3072)', line)
    if heap:
        return {'event': 'configured_heap', 'MiB': int(heap[1])}
    mode = re.fullmatch(r'\[pulse\] profiling=(true|false) tracing=(true|false) nativemem=(true|false)', line)
    if mode:
        return {'event': 'workload_mode', 'profiling': mode[1] == 'true', 'tracing': mode[2] == 'true',
                'nativemem': mode[3] == 'true'}
    pulse = PULSE_SAMPLE.fullmatch(line)
    if pulse:
        cycle, phase, *values = pulse.groups()
        return {'event': 'pulse_sample', 'cycle': int(cycle), 'phase': phase, **dict(zip(PULSE_KEYS, map(int, values)))}
    prefix = '[chaos] antagonist started: '
    if line.startswith(prefix) and line[len(prefix):] in ANTAGONISTS:
        return {'event': 'antagonist_start', 'name': line[len(prefix):]}
    rc = re.fullmatch(r'RC=(\d{1,3}) \(elapsed (\d{1,6})s of (120|330)s requested\)', line)
    if rc:
        return {'event': 'harness_exit', 'rc': int(rc[1]), 'elapsed_s': int(rc[2]), 'requested_s': int(rc[3])}
    governor = re.fullmatch(r'\[chaos\] memory-governor '
                            r'(throttling(?: \(inline\))?|released|critical(?: \(inline\)|-released)?) '
                            r'cgroup=(\d{1,2}[.,]\d{2}) heap=(\d{1,2}[.,]\d{2})', line)
    if governor:
        return {'event': 'governor', 'state': governor[1],
                'cgroup_ratio': float(governor[2].replace(',', '.')),
                'heap_used_ratio': float(governor[3].replace(',', '.'))}
    if re.match(r'^(?:Terminating due to |Exception in thread "[^"]+" )java\.lang\.OutOfMemoryError(?::|$)', line):
        return {'event': 'java_heap_oom'} if 'Java heap space' in line else {'event': 'java_oom'}
    return None


class Milestones:
    """Tail only complete lines; discard oversized lines without leaking their suffix."""

    def __init__(self):
        self.positions = {}
        self.seen = set()

    def flush(self, path):
        offset, discard = self.positions.get(path, (0, False))
        new = []
        try:
            with path.open('rb') as log:
                log.seek(offset)
                for _ in range(512):
                    start = log.tell()
                    line = log.readline(4096)
                    if not line.endswith(b'\n'):
                        if len(line) == 4096:
                            discard = True
                            continue
                        log.seek(start)
                        break
                    parsed = None if discard else marker(line.decode(errors='replace').rstrip('\r\n'))
                    discard = False
                    if parsed:
                        key = tuple(sorted(parsed.items()))
                        if parsed['event'] == 'governor' or key not in self.seen:
                            emit('workload_milestone', parsed)
                            new.append(parsed)
                        if parsed['event'] != 'governor':
                            self.seen.add(key)
                self.positions[path] = (log.tell(), discard)
        except OSError:
            pass
        return new


def as_bytes(number, unit):
    return int(number) * {'': 1, 'B': 1, 'KB': 1024, 'MB': 1024**2, 'GB': GIB}[unit]


def parse_nmt(output):
    fields = {}
    sample = re.compile(r'^\s*(?:Total:|\-\s+([A-Za-z ]+)\s+\()\s*reserved=\d+(?:[KMG]?B)?[, ]+\s*'
                        r'committed=(\d+)([KMG]?B)?(?=\s|\)|,|$)', re.MULTILINE)
    for match in sample.finditer(output):
        category, value, unit = match.groups()
        if category is None or category.strip() in NMT_CATEGORIES:
            fields['Total' if category is None else category.strip()] = as_bytes(value, unit or '')
    if 'Total' not in fields or 'Java Heap' not in fields:
        return None
    nonheap = fields['Total'] - fields['Java Heap']
    if nonheap < 0:
        return None
    return {'committed_by_category_B': fields, 'tracked_nonheap_committed_B': nonheap}


def nmt_snapshot(proc, pid, current_file, run_command=subprocess.run):
    """Use the target JDK's diagnostic tool, with a fixed tool heap and deadline."""
    try:
        used = int(current_file.read_text().strip())
    except (ValueError, OSError):
        return {'status': 'cgroup_unavailable'}
    if used >= PROBE_CEILING_B:
        return {'status': 'deferred_near_cap', 'cgroup_before_B': used}
    try:
        executable = Path(os.readlink(proc / pid / 'exe'))
        if executable.name != 'java' or not executable.is_absolute():
            return {'status': 'not_java'}
        result = run_command([str(executable.with_name('jcmd')), '-J-Xms32m', '-J-Xmx128m', pid,
                              'VM.native_memory', 'summary', 'scale=KB'], capture_output=True,
                             text=True, errors='replace', timeout=4, env={'LANG': 'C', 'PATH': os.defpath})
    except subprocess.TimeoutExpired:
        return {'status': 'diagnostic_timeout', 'cgroup_before_B': used}
    except OSError:
        return {'status': 'tool_unavailable', 'cgroup_before_B': used}
    parsed = parse_nmt(result.stdout) if result.returncode == 0 else None
    if parsed is None:
        return {'status': 'nmt_unavailable', 'cgroup_before_B': used}
    return {'status': 'ok', 'cgroup_before_B': used, **parsed}
