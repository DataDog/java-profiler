# Copyright 2026, Datadog, Inc.

import contextlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

with patch.object(sys, 'path', [str(Path(__file__).parents[1]), *sys.path]):
    import zing_resident_memory as resident


def counter(label, value, second=0, event='datadog.ProfilerCounter'):
    return {'type': event, 'values': {'startTime': f'2026-12-31T11:00:{second:02}.000000123Z',
                                     'name': {'value': label}, 'count': value}}


class ResidentMemoryTest(unittest.TestCase):
    def test_private_shared_named_and_file_pages_are_not_conflated(self):
        fixture = [('rw-p', '', 4), ('rw-p', '[anon:private-fixture]', 6), ('rw-s', '/memfd:unincluded', 18),
                   ('rw-s', '[anon_shmem:unincluded]', 3), ('rw-p', '[heap]', 8), ('rw-p', '[stack]', 2),
                   ('r-xp', '/private-fixture/libjavaProfiler.so (deleted)', 10),
                   ('r-xp', '/private-fixture/libjvm.so', 5), ('rw-p', '/private-fixture/data', 12),
                   ('r-xp', '[vdso]', 1)]
        lines = '\n'.join(f'{i:03x}0-{i:03x}1 {perms} 00000000 00:00 0 {name}\n'
                          f'Rss: {rss} kB\nAnonymous: 1 kB\nPss: 1 kB\nPrivate_Dirty: 1 kB\nAnonHugePages: 0 kB'
                          for i, (perms, name, rss) in enumerate(fixture)).splitlines()
        report = resident.aggregate_maps(lines)
        self.assertEqual({k: v['Rss']//1024 for k, v in report.items()}, {
            'anonymous_private': 10, 'anonymous_shared': 3, 'shared_backing': 18, 'brk_heap': 8,
            'named_stack': 2, 'profiler_library': 10, 'jvm_library': 5, 'other_file': 12, 'kernel_special': 1})
        self.assertEqual(report['anonymous_private'], {'Rss': 10240, 'Anonymous': 2048, 'Pss': 2048,
                                                     'Private_Dirty': 2048, 'AnonHugePages': 0, 'mappings': 2})
        self.assertNotIn('private-fixture', json.dumps(report))
        self.assertIsNone(resident.aggregate_maps(['Rss: 15 kB']))

    def test_proc_reader_reports_pid_timeout_and_parse_failures(self):
        with tempfile.TemporaryDirectory() as d:
            proc = Path(d)
            self.assertEqual(resident.maps_snapshot(proc, []), {'status': 'workload_pid_unavailable'})
            self.assertEqual(resident.maps_snapshot(proc, ['22']), {'status': 'smaps_unavailable'})
            (proc / '22').mkdir()
            (proc / '22' / 'smaps').write_text('0000-0001 rw-p 0000 00:00 0\nRss: 4 kB\n')
            result = resident.maps_snapshot(proc, ['22'])
            self.assertEqual(result['status'], 'ok')
            self.assertEqual(result['by_mapping']['anonymous_private']['Rss'], 4096)
            with patch.object(subprocess, 'run', side_effect=subprocess.TimeoutExpired('fixture', 2)) as run:
                self.assertEqual(resident.maps_snapshot(proc, ['22'], run), {'status': 'smaps_timeout'})
                self.assertEqual(run.call_args.kwargs['timeout'], 2)

    def test_only_known_counters_survive_and_newer_event_wins(self):
        label = 'native_mem_live_bytes.calltrace'
        total = counter(resident.TRACE_TOTAL, 1100)
        total['values']['name'] = resident.TRACE_TOTAL  # jfr print flattens the counter-name type.
        values = resident.read_counters({'recording': {'events': [
            counter(label, 800, 8), counter(label, 500, 4), counter(label, 50, 0, 'other.event'),
            counter('native_mem_live_bytes.private-fixture', 99), total,
            counter('native_mem_max_bytes.ctimer', -1)]}})
        self.assertEqual({k: v[1] for k, v in values.items()}, {label: 800, resident.TRACE_TOTAL: 1100})
        failed = lambda *a, **kw: subprocess.CompletedProcess(a, 1, 'raw-error-not-for-trace')
        self.assertEqual(resident.recording_counters('jfr', Path('test.jfr'), failed), {})

    def test_phase_selects_recent_recordings_bounds_retention_and_reports_missing(self):
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()) as trace:
            directory = Path(d)
            observer = resident.Observe(directory, 'jfr')

            def add(index, when, size=1):
                path = directory / f'dd-profiler-debug-{index}.jfr'
                with path.open('wb') as f:
                    f.truncate(size)
                os.utime(path, (when, when))
                return path

            nearest = add(0, 97)
            old = add(1, 72)
            aged = add(2, 71)
            expired = add(3, 70)
            huge = add(4, 98, 8 * resident.MIB + 1)
            writing = add(5, 99.5)
            with patch.object(resident.time, 'time', return_value=100):
                observer.sample(directory, [], [{'event': 'pulse_sample', 'cycle': 0, 'phase': 'baseline'}], {})
            self.assertEqual(observer.phases[(0, 'baseline')][1], [(97, nearest)])
            self.assertTrue(old.exists() and aged.exists() and writing.exists())
            self.assertFalse(expired.exists() or huge.exists())
            for i in range(6, 10):
                add(i, 101+i)
            self.assertEqual(observer.recent(120)[0][0], 110)
            self.assertTrue(nearest.exists())
            with patch.object(resident.time, 'time', return_value=150):
                observer.sample(directory, [], [{'event': 'pulse_sample', 'cycle': 1, 'phase': 'idle_end'},
                                                {'event': 'pulse_sample', 'cycle': 0, 'phase': 'warmup'}], {})
            with patch.object(resident, 'recording_counters', return_value={resident.TRACE_TOTAL: (90, 42)}) as read:
                self.assertEqual(observer.report(), 1)
                read.assert_called_once_with('jfr', nearest)
            self.assertIn('"event_age_ms":[10000]', trace.getvalue())
            self.assertIn('"status":"no_counters"', trace.getvalue())
            self.assertNotIn('debug-0', trace.getvalue())

    def test_configuration_rejects_coverage_or_heap_changes(self):
        for option in ('CHAOS_DIAG_PROFILER_OFF', 'CHAOS_DIAG_NATIVEMEM_OFF', 'CHAOS_DIAG_SMALL_HEAP'):
            with patch.dict(os.environ, {option: '1'}, clear=True), self.assertRaisesRegex(ValueError, 'full profiling'):
                resident.main()
        with patch.dict(os.environ, {}, clear=True), tempfile.TemporaryDirectory() as d:
            limit = Path(d) / 'limit'
            limit.write_text('123')
            with patch.object(resident, 'prepare_runtime', return_value=(limit,)), \
                    self.assertRaisesRegex(ValueError, 'did not admit 8 GiB'):
                resident.main()


if __name__ == '__main__':
    unittest.main()
