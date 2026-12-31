# Copyright 2026, Datadog, Inc.

"""Compare resident mappings and profiler counters at the same quiet phases."""

import datetime
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

from zing_jvm_evidence import emit
from zing_workload_8g import LIMIT, prepare_runtime, run
from zing_workload_pulses import PULSE_COMMAND, complete_pulses, prepare_driver, prepare_profiler

MAP = re.compile(r'^[0-9a-f]+-[0-9a-f]+\s+([rwxps-]{4})\s+[0-9a-f]+\s+[0-9a-f]+:[0-9a-f]+\s+\d+(?:\s+(.+))?$')
MAP_FIELDS = ('Rss', 'Pss', 'Anonymous', 'Private_Dirty', 'AnonHugePages')
MAP_VALUE = re.compile(r'^(Rss|Pss|Anonymous|Private_Dirty|AnonHugePages):\s+(\d+) kB$')
CATEGORIES = ('calltrace', 'dictionary', 'thread_filter', 'native_symbols', 'line_tables', 'perf', 'thread_local',
              'thread_info', 'jfr_buffers', 'method_map', 'liveness', 'wallclock', 'ctimer', 'misc')
COUNTER = re.compile(r'^native_mem_(live|max|chunk_overhead|post_flush_live)_bytes\.(' + '|'.join(CATEGORIES) + r')$')
TRACE_TOTAL = 'native_mem_max_observed_total_bytes'
MIB = 1024**2


def map_role(perms, name):
    if not name or name.startswith(('[anon:', '[anon_shmem:')):
        return 'anonymous_shared' if perms.endswith('s') else 'anonymous_private'
    if name == '[heap]':
        return 'brk_heap'
    if name.startswith('[stack'):
        return 'named_stack'
    if name.startswith(('/memfd:', '/dev/shm/', '/dev/zero', '/SYSV')):
        return 'shared_backing'
    if name.startswith('/'):
        if re.search(r'/(?:libjavaProfiler|libddprof)[\w.-]*\.so(?: \(deleted\))?$', name):
            return 'profiler_library'
        if re.search(r'/(?:libjvm|libzing[^/]*)\.so(?: \(deleted\))?$', name):
            return 'jvm_library'
        return 'other_file'
    return 'kernel_special'


def aggregate_maps(lines):
    """Sum known fields by fixed categories. Paths and addresses never leave the reader."""
    groups = {}
    totals = None
    for i, line in enumerate(lines):
        if i == 1_000_000:
            return None
        if header := MAP.fullmatch(line.rstrip()):
            role = map_role(header[1], header[2] or '')
            totals = groups.setdefault(role, dict.fromkeys((*MAP_FIELDS, 'mappings'), 0))
            totals['mappings'] += 1
        elif totals is not None and (counter := MAP_VALUE.fullmatch(line.rstrip())):
            totals[counter[1]] += int(counter[2]) * 1024
    return groups or None


def maps_snapshot(proc, pids, run_command=subprocess.run):
    """Bound the /proc walk so a slow kernel read cannot hold the workload sampler."""
    if len(pids) != 1:
        return {'status': 'workload_pid_unavailable'}
    try:
        result = run_command([sys.executable, __file__, '--smaps', str(proc / pids[0] / 'smaps')],
                             capture_output=True, text=True, timeout=2)
        report = json.loads(result.stdout) if result.returncode == 0 else None
    except subprocess.TimeoutExpired:
        return {'status': 'smaps_timeout'}
    except (OSError, ValueError):
        return {'status': 'smaps_unavailable'}
    return {'status': 'ok', 'by_mapping': report} if report else {'status': 'smaps_unavailable'}


def read_counters(document):
    """Keep exact ddprof counter labels and the latest event time within the recording."""
    result = {}
    for event in document['recording']['events']:
        if event['type'] != 'datadog.ProfilerCounter':
            continue
        values = event['values']
        name, count = values['name'], values['count']
        label = name.get('value') if isinstance(name, dict) else name
        if not isinstance(label, str) or (label != TRACE_TOTAL and not COUNTER.fullmatch(label)):
            continue
        if type(count) is not int or count < 0:
            continue
        when = datetime.datetime.fromisoformat(values['startTime']).timestamp()
        if label not in result or result[label][0] <= when:
            result[label] = (when, count)
    return result


def recording_counters(tool, path, run_command=subprocess.run):
    try:
        result = run_command([tool, '-J-Xmx128m', 'print', '--json', '--events', 'datadog.ProfilerCounter', path],
                             capture_output=True, text=True, timeout=8)
        return read_counters(json.loads(result.stdout)) if result.returncode == 0 else {}
    except (OSError, subprocess.TimeoutExpired, ValueError, KeyError, TypeError):
        return {}


class Observe:
    """Retain only small recent recordings and the nearest candidates for four phases."""

    def __init__(self, directory, tool):
        self.directory = directory
        self.tool = tool
        self.phases = {}

    def recent(self, now):
        candidates = []
        pinned = {path for _, records in self.phases.values() for _, path in records}
        for path in self.directory.glob('dd-profiler-debug-*.jfr'):
            try:
                stat = path.stat()
                if now - stat.st_mtime < 1:
                    continue
                if stat.st_size == 0 or stat.st_size > 8 * MIB:
                    path.unlink(missing_ok=True)
                else:
                    candidates.append((stat.st_mtime, path))
            except OSError:
                continue
        candidates.sort(reverse=True)
        for _, path in candidates[3:]:
            if path not in pinned:
                try:
                    path.unlink(missing_ok=True)
                except OSError:
                    pass
        return [record for record in candidates[:3] if now - record[0] <= 22][:2]

    def sample(self, proc, pids, marks, detail):
        now = time.time()
        records = self.recent(now)
        for mark in marks:
            phase = (mark.get('cycle'), mark.get('phase'))
            if mark['event'] != 'pulse_sample' or phase[1] not in ('baseline', 'idle_end'):
                continue
            if phase in self.phases:
                continue
            self.phases[phase] = (now, records)
            emit('phase_resident', {'cycle': phase[0], 'phase': phase[1], 'sample_unix_ms': int(now * 1000),
                                    'cgroup': detail, **maps_snapshot(proc, pids)})

    def report(self):
        cache = {}
        count = 0
        for (cycle, phase), (when, records) in sorted(self.phases.items()):
            latest = {}
            for _, path in records:
                if path not in cache:
                    cache[path] = recording_counters(self.tool, path)
                for name, (timestamp, value) in cache[path].items():
                    if name not in latest or latest[name][0] <= timestamp:
                        latest[name] = (timestamp, value)
            count += bool(latest)
            emit('phase_profiler_counters', {'cycle': cycle, 'phase': phase,
                 'status': 'ok' if latest else 'no_counters',
                 'counters_B': {k: value for k, (_, value) in latest.items()},
                 'event_age_ms': sorted({round((when - stamp) * 1000) for stamp, _ in latest.values()})})
        return count


def main():
    if any(os.environ.get(key) == '1' for key in ('CHAOS_DIAG_SMALL_HEAP', 'CHAOS_DIAG_PROFILER_OFF',
                                                  'CHAOS_DIAG_NATIVEMEM_OFF')):
        raise ValueError('Expected full profiling and the baseline heap')
    files = prepare_runtime()
    if files[0].read_text().strip() != str(LIMIT):
        raise ValueError('Runner did not admit 8 GiB; no resident-memory workload started')
    prepare_profiler()
    jdk = prepare_driver()
    with tempfile.TemporaryDirectory(prefix='zing-private-jfr-') as directory:
        os.environ['DD_PROFILING_DEBUG_DUMP_PATH'] = directory
        observer = Observe(Path(directory), jdk / 'bin' / 'jfr')
        result = run(*files, command=PULSE_COMMAND, verify=complete_pulses,
                     workload='three-pulse workload', observe=observer.sample)
        count = observer.report()
    emit('resident_result', {'workload_rc': result, 'observed_phases': len(observer.phases), 'jfr_phases': count})
    return result


if __name__ == '__main__':
    try:
        if len(sys.argv) == 3 and sys.argv[1] == '--smaps':
            with Path(sys.argv[2]).open(errors='replace') as maps:
                print(json.dumps(aggregate_maps(maps)))
        else:
            raise SystemExit(main())
    except ValueError as error:
        raise SystemExit(str(error)) from None
    except OSError:
        raise SystemExit('Resident-memory diagnostic could not access a required file') from None
