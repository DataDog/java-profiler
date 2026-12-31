# Copyright 2026, Datadog, Inc.

import contextlib
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile


spec = importlib.util.spec_from_file_location('experiment', Path(__file__).parents[1] / 'zing_workload_8g.py')
experiment = importlib.util.module_from_spec(spec)
with patch.object(sys, 'path', [str(Path(__file__).parents[1]), *sys.path]):
    spec.loader.exec_module(experiment)
    import zing_workload_pulses as pulses
    import zing_workload_small_heap as small_heap
evidence = sys.modules['zing_jvm_evidence']


def workload(rc=0, elapsed=120, starts=13, clean=True):
    return ('[chaos] starting duration=PT2M antagonists=[]\n'
            + ''.join(f'[chaos] antagonist started: task-{i}\n' for i in range(starts))
            + ('[chaos] completed cleanly\n' if clean else '')
            + f'RC={rc} (elapsed {elapsed}s of 120s requested)\n')


class ExperimentTest(unittest.TestCase):
    def test_exact_artifact_only_and_token_not_forwarded(self):
        with tempfile.TemporaryDirectory() as d:
            jar = Path(d) / 'libs/chaos.jar'

            def open_url(req, timeout):
                self.assertEqual(req.full_url, 'https://example.test/api/v4/projects/3555/jobs/2424644972/artifacts/'
                                 'ddprof-stresstest/build/libs/chaos.jar')
                self.assertEqual(timeout, 30)
                self.assertEqual(req.unredirected_hdrs['Job-token'], 'fixture-token')
                self.assertEqual(req.headers, {})
                return io.BytesIO(b'fixture')

            with self.assertRaisesRegex(ValueError, 'checksum mismatch'):
                experiment.fetch_jar(jar, 'https://example.test/api/v4', '3555', 'fixture-token', open_url)
            self.assertFalse(jar.exists())
            with patch.object(experiment, 'JAR_SHA', hashlib.sha256(b'fixture').hexdigest()):
                experiment.fetch_jar(jar, 'https://example.test/api/v4', '3555', 'fixture-token', open_url)
            self.assertEqual(jar.read_bytes(), b'fixture')

    def test_memory_files_require_process_membership(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            v2 = root / 'job'
            v1 = root / 'memory'
            for group, limit in ((v2, 'memory.max'), (v1, 'memory.limit_in_bytes')):
                group.mkdir()
                (group / limit).touch()
                (group / 'cgroup.procs').write_text('123\n456\n')
            self.assertEqual(experiment.memory_files(root, '0::/job', 123),
                             tuple(v2 / n for n in ('memory.max', 'memory.current', 'memory.peak')))
            self.assertEqual(experiment.memory_files(root, '5:memory:/nested', 123),
                             tuple(v1 / n for n in ('memory.limit_in_bytes', 'memory.usage_in_bytes', 'memory.max_usage_in_bytes')))
            with self.assertRaisesRegex(ValueError, 'No runner memory cgroup'):
                experiment.memory_files(root, '0::/job', 12)

    def test_v2_categories_pressure_and_process_roles(self):
        with tempfile.TemporaryDirectory() as d:
            group = Path(d) / 'group'
            proc = Path(d) / 'proc'
            group.mkdir()
            (group / 'memory.stat').write_text('anon 64\nfile 32\nshmem 8\nkernel 16\nignored 17\n')
            (group / 'memory.pressure').write_text('some avg10=0.00 total=10\nfull avg10=0.00 total=7\n')
            (group / 'memory.events').write_text('max 81\noom 2\noom_kill 1\n')
            (group / 'cgroup.procs').write_text('12\n13\n14\n15\n16\n17\n17\n')
            for pid, name, argv in (
                (12, 'java', b'java\0spurious-fixture\0-jar\0/work/chaos.jar\0'),
                (13, 'java', b'java\0-jar\0/elsewhere.jar\0'),
                (14, 'java', None),
                (16, 'bash', None),
                (17, 'python3', None),
            ):
                folder = proc / str(pid)
                folder.mkdir(parents=True)
                (folder / 'status').write_text(f'Name:\t{name}\nVmRSS:\t10 kB\nRssAnon:\t8 kB\n'
                                               'RssFile:\t1 kB\nRssShmem:\t1 kB\n')
                if argv is not None:
                    (folder / 'cmdline').write_bytes(argv)
            report = experiment.memory_detail(group / 'memory.current', 100, 101, proc)
            self.assertEqual(report['current_B'], 100)
            self.assertEqual(report['peak_B'], 101)
            self.assertEqual(report['stat_B'], {'anon': 64, 'file': 32, 'shmem': 8, 'kernel': 16})
            self.assertEqual(report['stall_total_us'], {'some': 10, 'full': 7})
            self.assertEqual(report['events'], {'max': 81, 'oom': 2, 'oom_kill': 1})
            self.assertTrue(report['procs_readable'])
            self.assertEqual(report['unreadable_or_exited_processes'], 1)
            roles = report['rss_by_role']
            self.assertEqual(set(roles), {'chaos_jvm', 'other', 'java_other', 'java_unclassified'})
            self.assertEqual(roles['chaos_jvm'], {'processes': 1, 'VmRSS_sum_B': 10240, 'RssAnon_sum_B': 8192,
                                                'RssFile_sum_B': 1024, 'RssShmem_sum_B': 1024})
            self.assertEqual(roles['other']['processes'], 2)
            self.assertEqual(roles['other']['RssAnon_sum_B'], 16384)
            self.assertNotIn('spurious-fixture', json.dumps(report))

    def test_v1_and_missing_optional_data(self):
        with tempfile.TemporaryDirectory() as d:
            group = Path(d)
            (group / 'memory.stat').write_text('total_rss 128\ntotal_cache 64\nfile 32\n')
            (group / 'memory.oom_control').write_text('under_oom 1\n')
            report = experiment.memory_detail(group / 'memory.usage_in_bytes', 200, None, group)
            self.assertEqual(report['stat_B'], {'total_rss': 128, 'total_cache': 64})
            self.assertEqual(report['events'], {'under_oom': 1})
            self.assertIsNone(report['peak_B'])
            self.assertEqual(report['stall_total_us'], {})
            self.assertFalse(report['procs_readable'])
            self.assertEqual(report['rss_by_role'], {})

    def test_milestones_never_forward_unknown_text_or_partial_lines(self):
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()) as trace:
            log = Path(d) / 'harness.log'
            log.write_text('fixture-marker-not-for-trace\n' + 'x' * 4096 + '[chaos] completed cleanly\n'
                           '[chaos] starting duration=PT2M antagonists=[fixture-marker-not-for-trace]\n'
                           '[chaos] antagonist started: thread-churn\n'
                           '[chaos] antagonist started: fixture-marker-not-for-trace\n'
                           '[chaos] memory-governor critical (inline) cgroup=0,93 heap=0,50\n'
                           '[chaos] completed')
            milestones = evidence.Milestones()
            milestones.flush(log)
            self.assertNotIn('main_complete', trace.getvalue())
            with log.open('a') as f:
                f.write(' cleanly\nRC=0 (elapsed 120s of 120s requested)\n'
                        'Terminating due to java.lang.OutOfMemoryError: Java heap space\n')
            milestones.flush(log)
            milestones.flush(log)
            self.assertNotIn('fixture-marker-not-for-trace', trace.getvalue())
            events = [json.loads(line.removeprefix('workload_milestone ')) for line in trace.getvalue().splitlines()]
            self.assertEqual([e['event'] for e in events], ['main_start', 'antagonist_start', 'governor',
                                                           'main_complete', 'harness_exit', 'java_heap_oom'])
            self.assertEqual(events[2], {'event': 'governor', 'state': 'critical (inline)', 'cgroup_ratio': 0.93,
                                         'heap_used_ratio': 0.5})
            self.assertEqual(events[4], {'event': 'harness_exit', 'rc': 0, 'elapsed_s': 120, 'requested_s': 120})

    def test_nmt_tracks_commitment_not_rss_and_requires_heap_and_total(self):
        sample = ('Total: reserved=5400KB, committed=4000KB\n'
                  '-                 Java Heap (reserved=3072KB, committed=2048KB)\n'
                  '-                     Thread (reserved=1000KB, committed=128KB)\n'
                  '-                      Class (reserved=1000, committed=512)\n'
                  '-            Arbitrary Label (reserved=1000, committed=512)\n')
        self.assertEqual(evidence.parse_nmt(sample), {
            'committed_by_category_B': {'Total': 4096000, 'Java Heap': 2097152, 'Thread': 131072, 'Class': 512},
            'tracked_nonheap_committed_B': 1998848})
        self.assertIsNone(evidence.parse_nmt(sample.replace('Java Heap', 'Unknown')))
        self.assertIsNone(evidence.parse_nmt(sample.replace('committed=4000KB', 'committed=1000KB')))

    def test_nmt_attach_is_bounded_and_skipped_near_cap(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            current = root / 'memory.current'
            current.write_text(str(evidence.PROBE_CEILING_B))
            with patch.object(evidence.os, 'readlink') as readlink:
                self.assertEqual(evidence.nmt_snapshot(root, '123', current)['status'], 'deferred_near_cap')
                readlink.assert_not_called()
            current.write_text('123')
            with patch.object(evidence.os, 'readlink', return_value='/opt/zing/bin/java'):
                def runner(argv, **kwargs):
                    self.assertEqual(argv, ['/opt/zing/bin/jcmd', '-J-Xms32m', '-J-Xmx128m', '123',
                                           'VM.native_memory', 'summary', 'scale=KB'])
                    self.assertEqual(kwargs['timeout'], 4)
                    self.assertEqual(set(kwargs['env']), {'LANG', 'PATH'})
                    raise subprocess.TimeoutExpired(argv, 4)

                self.assertEqual(evidence.nmt_snapshot(root, '123', current, runner),
                                 {'status': 'diagnostic_timeout', 'cgroup_before_B': 123})
                with patch.object(evidence, 'parse_nmt', return_value={'tracked_nonheap_committed_B': 10}):
                    success = lambda *a, **kw: subprocess.CompletedProcess(a, returncode=0, stdout='test')
                    self.assertEqual(evidence.nmt_snapshot(root, '123', current, success)['status'], 'ok')
                unavailable = lambda *a, **kw: subprocess.CompletedProcess(a, returncode=1, stdout='private-fixture')
                self.assertEqual(evidence.nmt_snapshot(root, '123', current, unavailable),
                                 {'status': 'nmt_unavailable', 'cgroup_before_B': 123})
            with patch.object(evidence.os, 'readlink', return_value='/bin/python3'):
                self.assertEqual(evidence.nmt_snapshot(root, '123', current)['status'], 'not_java')
            with patch.object(evidence.os, 'readlink', side_effect=FileNotFoundError):
                self.assertEqual(evidence.nmt_snapshot(root, '123', current)['status'], 'tool_unavailable')
            current.unlink()
            self.assertEqual(evidence.nmt_snapshot(root, '123', current)['status'], 'cgroup_unavailable')

    def test_artifact_download_rejects_over_limit_even_with_matching_digest(self):
        with tempfile.TemporaryDirectory() as d:
            target = Path(d) / 'profiler.jar'
            data = b'fixture'
            with self.assertRaisesRegex(ValueError, 'job 42 artifact size or checksum mismatch'):
                experiment.fetch_artifact(target, 'https://example.test/api/v4', '3555', 'fixture-token', 42,
                                          'file.jar', hashlib.sha256(data).hexdigest(), len(data)-1,
                                          lambda *a, **kw: io.BytesIO(data))
            self.assertFalse(target.exists())

    def test_pulses_stage_only_the_original_profiler_build(self):
        with tempfile.TemporaryDirectory() as d:
            jar = Path(d) / pulses.DDPROF_JAR.name
            calls = []
            with patch.object(pulses, 'DDPROF_JAR', jar), patch.dict(os.environ, {
                    'CI_API_V4_URL': 'https://example.test/api/v4', 'CI_PROJECT_ID': '3555',
                    'CI_JOB_TOKEN': 'fixture-token'}, clear=True):
                pulses.prepare_profiler(lambda *args: calls.append(args))
                self.assertEqual(calls, [(jar, 'https://example.test/api/v4', '3555', 'fixture-token',
                                          2424484676, jar, pulses.DDPROF_SHA, 8 * 1024**2)])
                (jar.parent / 'ddprof-unrelated.jar').touch()
                with self.assertRaisesRegex(ValueError, 'selection ambiguous'):
                    pulses.prepare_profiler(lambda *args: calls.append(args))
                self.assertEqual(len(calls), 1)

    def test_diagnostic_switches_change_only_the_selected_jvm_arguments(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            utils = root / 'utils'
            bin_dir = root / 'bin'
            work = root / 'work'
            for directory in (utils, bin_dir, work):
                directory.mkdir()
            harness = utils / 'run-chaos-harness.sh'
            shutil.copyfile(Path(__file__).parents[3] / 'utils' / harness.name, harness)
            for relative in ('ddprof-lib/build/libs/ddprof-fixture.jar',
                             'ddprof-stresstest/build/libs/chaos.jar', 'work/dd-java-agent.jar'):
                file = root / relative
                file.parent.mkdir(parents=True, exist_ok=True)
                file.touch()
            for path, body in ((utils / 'patch-dd-java-agent.sh', 'touch "$OUTPUT_JAR"'),
                               (bin_dir / 'java', 'echo "java version fixture"'),
                               (bin_dir / 'find', 'echo /fixture/libtcmalloc_minimal.so.4'),
                               (bin_dir / 'rm', ':'),
                               (bin_dir / 'timeout', 'printf "ARG:%s\\n" "$@"')):
                path.write_text('#!/bin/bash\n' + body + '\n')
                path.chmod(0o755)
            env = {'PATH': f'{bin_dir}:/usr/bin:/bin', 'CHAOS_WORK_DIR': str(work)}
            command = [shutil.which('bash'), str(harness), '330', 'profiler+tracer', 'tcmalloc']
            baseline = subprocess.check_output(command, env=env, text=True, stderr=subprocess.PIPE)
            control = subprocess.check_output(command, env={**env, 'CHAOS_DIAG_PROFILER_OFF': '1'},
                                              text=True, stderr=subprocess.PIPE)
            self.assertIn('ARG:-Ddd.trace.enabled=true', control)
            self.assertIn('ARG:-Ddd.profiling.enabled=true', baseline)
            self.assertIn('ARG:-Ddd.profiling.enabled=false', control)
            self.assertEqual(re.findall(r'^ARG:.*$', control, re.MULTILINE),
                             re.findall(r'^ARG:.*$', baseline.replace('profiling.enabled=true',
                                                                     'profiling.enabled=false'), re.MULTILINE))
            native_off = subprocess.check_output(command, env={**env, 'CHAOS_DIAG_NATIVEMEM_OFF': '1'},
                                                 text=True, stderr=subprocess.PIPE)
            self.assertIn('ARG:-Ddd.profiling.ddprof.nativemem.enabled=true', baseline)
            self.assertIn('ARG:-Ddd.profiling.ddprof.nativemem.enabled=false', native_off)
            self.assertEqual(re.findall(r'^ARG:.*$', native_off, re.MULTILINE),
                             re.findall(r'^ARG:.*$', baseline.replace('nativemem.enabled=true',
                                                                     'nativemem.enabled=false'), re.MULTILINE))
            smaller = subprocess.check_output(command, env={**env, 'CHAOS_DIAG_SMALL_HEAP': '1'},
                                              text=True, stderr=subprocess.PIPE)
            self.assertIn('ARG:-Xmx3072m', baseline)
            self.assertIn('ARG:-Xms3072m', baseline)
            self.assertIn('chaos_heap_MiB=2048', smaller)
            self.assertEqual(re.findall(r'^ARG:.*$', smaller, re.MULTILINE),
                             re.findall(r'^ARG:.*$', re.sub(r'(-Xm[sx])3072m', r'\g<1>2048m', baseline), re.MULTILINE))
            self.assertEqual(evidence.marker('chaos_heap_MiB=2048'), {'event': 'configured_heap', 'MiB': 2048})
            self.assertEqual(evidence.marker('[pulse] profiling=true tracing=true nativemem=false'),
                             {'event': 'workload_mode', 'profiling': True, 'tracing': True, 'nativemem': False})

    def test_pulse_completion_proves_idle_windows_and_full_antagonist_set(self):
        def row(cycle, phase, elapsed_ms, started=0):
            values = dict.fromkeys(evidence.PULSE_KEYS, -1)
            values.update(started=started, elapsed_ms=elapsed_ms)
            return f'[pulse] cycle={cycle} phase={phase} ' + ' '.join(f'{k}={v}' for k, v in values.items())

        lines = [row(0, 'warmup', 0), row(0, 'baseline', 30000)]
        for cycle in range(1, 4):
            offset = 30000 + (cycle - 1) * 80000
            lines.extend([row(cycle, 'active_start', offset, 13), row(cycle, 'active_end', offset+15000, 13),
                          row(cycle, 'idle_start', offset+16000), row(cycle, 'idle_mid', offset+46000),
                          row(cycle, 'idle_end', offset+76000)])
        lines += [row(3, 'complete', 280000), 'RC=0 (elapsed 280s of 330s requested)']
        self.assertTrue(pulses.complete_pulses('\n'.join(lines)))
        for old, new in [('330s', '120s'), ('RC=0', 'RC=3'), ('started=13', 'started=12'),
                         ('elapsed_ms=30000', 'elapsed_ms=29999'), ('elapsed_ms=45000', 'elapsed_ms=44999'),
                         ('elapsed_ms=106000', 'elapsed_ms=105999'), ('phase=complete', 'phase=idle_end')]:
            self.assertFalse(pulses.complete_pulses('\n'.join(lines).replace(old, new, 1)), old)
        self.assertIsNone(evidence.marker(lines[0] + ' private-fixture'))

    def test_overlay_keeps_original_classes_and_changes_only_entry_point(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            original, output = root / 'chaos.jar', root / 'overlay.jar'
            driver = root / pulses.DRIVER_CLASS
            driver.parent.mkdir(parents=True)
            driver.write_bytes(b'driver')
            manifest = b'Manifest-Version: 1.0\r\n' + pulses.ORIGINAL_MAIN + b'\r\n\r\n'
            with zipfile.ZipFile(original, 'w') as archive:
                archive.writestr('Main.class', b'original')
                archive.writestr(pulses.MANIFEST, manifest)
            pulses.overlay_driver(original, output, root)
            with zipfile.ZipFile(output) as archive:
                self.assertEqual(archive.read('Main.class'), b'original')
                self.assertEqual(archive.read(pulses.DRIVER_CLASS), b'driver')
                self.assertEqual(archive.read(pulses.MANIFEST), manifest.replace(pulses.ORIGINAL_MAIN, pulses.DRIVER_MAIN))
            with zipfile.ZipFile(original, 'a') as archive:
                archive.writestr('META-INF/archive.SF', b'fixture')
            with self.assertRaisesRegex(ValueError, 'signed JAR'):
                pulses.overlay_driver(original, output, root)

    def test_success_requires_full_clean_workload(self):
        self.assertTrue(experiment.complete(workload()))
        for data in (workload(rc=3), workload(elapsed=119), workload(starts=12), workload(clean=False),
                     workload().replace('PT2M', 'PT1M')):
            self.assertFalse(experiment.complete(data))

    def test_small_heap_requires_effective_heap_and_full_clean_workload(self):
        self.assertTrue(small_heap.complete_small_heap('chaos_heap_MiB=2048\n' + workload()))
        self.assertFalse(small_heap.complete_small_heap('chaos_heap_MiB=3072\n' + workload()))
        self.assertFalse(small_heap.complete_small_heap('chaos_heap_MiB=2048\n' + workload(rc=3)))
        for overrides in ({}, {'CHAOS_DIAG_PROFILER_OFF': '1'}, {'CHAOS_DIAG_NATIVEMEM_OFF': '1'}):
            env = {'CHAOS_DIAG_SMALL_HEAP': '1', **overrides} if overrides else {}
            with patch.dict(os.environ, env, clear=True), self.assertRaisesRegex(ValueError, 'heap-size diagnostic'):
                small_heap.main()
        files = tuple(map(Path, ('limit', 'current', 'peak')))
        with patch.dict(os.environ, {'CHAOS_DIAG_SMALL_HEAP': '1'}, clear=True), \
                patch.object(small_heap, 'prepare_runtime', return_value=files), \
                patch.object(small_heap, 'prepare_profiler') as prepare, patch.object(small_heap, 'run') as run:
            small_heap.main()
        prepare.assert_called_once_with()
        run.assert_called_once_with(*files, limit=6 * 1024**3, verify=small_heap.complete_small_heap)

    def test_admitted_cap_precedes_workload_and_reports_peak(self):
        calls = []

        def runner(argv, *, stdout, stderr):
            calls.append(argv)
            stdout.write(workload().encode())
            return subprocess.CompletedProcess(argv, returncode=0)

        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()) as logs:
            cwd = os.getcwd()
            os.chdir(d)
            try:
                limit, current, peak = map(Path, ('limit', 'current', 'peak'))
                limit.write_text(str(6 * 1024**3))
                with self.assertRaisesRegex(ValueError, 'did not admit exactly 8 GiB'):
                    experiment.run(limit, current, peak, runner)
                self.assertEqual(calls, [])
                limit.write_text(str(8 * 1024**3))
                current.write_text('12345')
                peak.write_text('67890')
                self.assertEqual(experiment.run(limit, current, peak, runner), 0)
                self.assertEqual(calls, [('.gitlab/reliability/chaos_check.sh', '--require-chaos-jar', '120',
                                          'profiler+tracer', 'tcmalloc')])
                samples = [json.loads(line.removeprefix('memory_sample ')) for line in logs.getvalue().splitlines()
                           if line.startswith('memory_sample ')]
                self.assertEqual([sample['peak_B'] for sample in samples], [67890, 67890])
                peak.unlink()
                failed = lambda *a, **kw: subprocess.CompletedProcess(a, returncode=1)
                self.assertEqual(experiment.run(limit, current, peak, failed), 1)
                final_sample = [line for line in logs.getvalue().splitlines() if line.startswith('memory_sample ')][-1]
                self.assertIsNone(json.loads(final_sample.removeprefix('memory_sample '))['peak_B'])
            finally:
                os.chdir(cwd)


if __name__ == '__main__':
    unittest.main()
