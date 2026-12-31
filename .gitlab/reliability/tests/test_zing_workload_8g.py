# Copyright 2026, Datadog, Inc.

import contextlib
import hashlib
import importlib.util
import io
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch


spec = importlib.util.spec_from_file_location('experiment', Path(__file__).parents[1] / 'zing_workload_8g.py')
experiment = importlib.util.module_from_spec(spec)
spec.loader.exec_module(experiment)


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

    def test_success_requires_full_clean_workload(self):
        self.assertTrue(experiment.complete(workload()))
        for data in (workload(rc=3), workload(elapsed=119), workload(starts=12), workload(clean=False),
                     workload().replace('PT2M', 'PT1M')):
            self.assertFalse(experiment.complete(data))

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
                self.assertIn('cgroup_peak_B=67890', logs.getvalue())
                peak.unlink()
                failed = lambda *a, **kw: subprocess.CompletedProcess(a, returncode=1)
                self.assertEqual(experiment.run(limit, current, peak, failed), 1)
                self.assertIn('cgroup_peak_B=unavailable', logs.getvalue())
            finally:
                os.chdir(cwd)


if __name__ == '__main__':
    unittest.main()
