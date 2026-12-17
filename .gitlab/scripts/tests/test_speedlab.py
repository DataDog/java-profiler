# Copyright 2026, Datadog, Inc.
"""Offline checks for the Speedlab fragment and the runner's artifact preflight."""

import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[3]
FRAGMENT = '.gitlab/benchmarks/speedlab.yml'
CONFIG = (ROOT / FRAGMENT).read_text()
PARENT = (ROOT / '.gitlab-ci.yml').read_text()
COMMON = (ROOT / '.gitlab/common.yml').read_text()
PRODUCER = (ROOT / '.gitlab/build-deploy/.gitlab-ci.yml').read_text()
BASE = '.speedlab-java-profiler-manual'
VERSION = '1.52.0-feature-SNAPSHOT'
RELEASE = f'ddprof-{VERSION}.jar'
LIBS = Path('ddprof-lib/build/libs')


def block(text, key, indent=0):
    """Read a block in the repository's indentation style, not arbitrary YAML."""
    prefix = ' ' * indent
    match = re.search(rf'^{prefix}{re.escape(key)}:\n((?:{prefix} +[^\n]+\n|\n)+)', text, re.M)
    if not match:
        raise AssertionError(f'No {key} block')
    return '\n'.join(line.strip() for line in match[1].splitlines()
                     if line.strip() and not line.lstrip().startswith('#'))


def matches(expression, variables):
    # Reject unsupported expressions rather than predicting GitLab behavior from them.
    for term in expression.split(' || '):
        name, operator, operand = re.fullmatch(r'\$(\w+)(?: (==|!=|=~) (.+))?', term).groups()
        value = variables.get(name)
        if operator == '=~':
            if value is not None and re.search(operand[1:-1], value):
                return True
        elif operator is None:
            if value:
                return True
        elif (value == (None if operand == 'null' else operand.strip('"'))) == (operator == '=='):
            return True
    return False


def outcome(rules, variables):
    for rule in re.split(r'^- ', rules, flags=re.M)[1:]:
        first, *settings = rule.splitlines()
        if first.startswith('if: '):
            if not matches(first.removeprefix("if: '").removesuffix("'"), variables):
                continue
        else:
            settings.insert(0, first)
        return dict(line.split(': ', 1) for line in settings)
    raise AssertionError('A rule must match')


class SpeedlabWiringTest(unittest.TestCase):
    def test_job_contract(self):
        self.assertIn('- benchmarks', block(PARENT, 'stages').splitlines())
        for setting in ('extends: .speedlab-sdk-benchmark', 'stage: benchmarks',
                        'interruptible: false', "CLEANUP: 'true'", 'GIT_STRATEGY: clone'):
            self.assertIn(setting, block(CONFIG, BASE).splitlines())
        base = CONFIG.split(f'{BASE}:\n', 1)[1]
        self.assertEqual(block(base, 'needs', 2), '- job: build-artifact\nartifacts: true')
        self.assertEqual(set(re.findall(r'^(speedlab-java-profiler-[\w-]+):$', CONFIG, re.M)), {
            'speedlab-java-profiler-petclinic-load', 'speedlab-java-profiler-petclinic-startup',
            'speedlab-java-profiler-dacapo-tomcat',
        })
        for job, suite in {
            'petclinic-load': 'java-load-petclinic-ddprof',
            'petclinic-startup': 'java-startup-petclinic-ddprof',
            'dacapo-tomcat': 'java-dacapo-tomcat-tracing-ddprof',
        }.items():
            self.assertEqual(block(CONFIG, f'speedlab-java-profiler-{job}'),
                             f"extends: {BASE}\nbefore_script:\n- export SPEEDLAB_SUITE='suites/java/{suite}.yaml'\n"
                             f'- !reference [{BASE}, before_script]')
        self.assertIn('python3 .gitlab/scripts/tests/test_speedlab.py', block(PARENT, 'shell-unit-tests'))

    def test_pins_and_activation(self):
        project_include = block(CONFIG, 'include')
        ref = re.fullmatch(r"- project: DataDog/apm-reliability/speedlab\nref: '([^']+)'\n"
                           r'file: /\.gitlab/ci-speedlab-template\.yml', project_include)[1]
        self.assertEqual(block(CONFIG.split(f'{BASE}:\n', 1)[1], 'before_script', 2),
                         f"- export SPEEDLAB_REF='{ref}' SPEEDLAB_SDK=java-profiler SPEEDLAB_HOST_ENV_VARS=''\n"
                         '- bash "$CI_PROJECT_DIR/.gitlab/benchmarks/check-speedlab-artifact.sh"\n'
                         '- !reference [.speedlab-sdk-benchmark, before_script]')
        self.assertRegex(ref, r'^[0-9a-f]{40}$')
        self.assertIn(f'- local: {FRAGMENT}', block(PARENT, 'include').splitlines())

    def test_rule_matrix(self):
        base = CONFIG.split(f'{BASE}:\n', 1)[1]
        release = block(COMMON.split('.skip-on-release:\n', 1)[1], 'rules', 2)
        rules = block(base, 'rules', 2).replace('- !reference [.skip-on-release, rules]', release)
        producer = block(PRODUCER.split('build-artifact:\n', 1)[1], 'rules', 2)
        producer = producer.replace('- !reference [.skip-on-release, rules]', release)
        manual = {'when': 'manual', 'allow_failure': 'true'}
        # The template's rules auto-run on SPEEDLAB_RUN; the fragment's overriding rules must stay manual with it set.
        for extra in ({}, {'SPEEDLAB_RUN': 'true'}):
            branch = dict(CI_COMMIT_BRANCH='feature', CI_PIPELINE_SOURCE='push') | extra
            for source in ('push', 'web'):
                env = branch | {'CI_PIPELINE_SOURCE': source}
                with self.subTest(env=env):
                    self.assertEqual(outcome(rules, env), manual)
                    self.assertEqual(outcome(producer, env), {'when': 'on_success'})
            for override in (
                {'CI_COMMIT_BRANCH': 'release/1.52'}, {'CI_COMMIT_TAG': 'v_1.52.0'},
                {'CI_COMMIT_BRANCH': 'mq-working-branch-main'}, {'CANCELLED': 'true'},
                *({'CI_PIPELINE_SOURCE': source} for source in
                  ('schedule', 'merge_request_event', 'pipeline', 'trigger', 'parent_pipeline', 'api')),
                *({'CI_PIPELINE_SOURCE': 'web', variable: '1'} for variable in
                  ('JDK_VERSION', 'DEBUG_LEVEL', 'HASH', 'DOWNSTREAM')),
            ):
                with self.subTest(override=override, extra=extra):
                    self.assertEqual(outcome(rules, branch | override), {'when': 'never'})


class ArtifactHandoffTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.work = Path(temp.name)

    def fixture(self, name, content, version=VERSION):
        producer = self.work / name / 'producer'
        (producer / LIBS).mkdir(parents=True)
        (producer / 'version.txt').write_text(f'com.datadoghq:ddprof:{version}\n')
        # Classifier JARs sort before the release JAR, so a first-glob-match selector would pick one.
        decoys = [(f'ddprof-{version}-{classifier}.jar', b'decoy') for classifier in ('debug', 'sources')]
        for filename, payload in [*decoys, (f'ddprof-{version}.jar', content)]:
            with ZipFile(producer / LIBS / filename, 'w') as jar:
                jar.writestr('com/datadoghq/profiler/JavaProfiler.class', payload)
                jar.writestr('META-INF/native-libs/linux-x64/libjavaProfiler.so', payload)
        # Model extraction into an empty runner checkout using the actual producer paths.
        archive = self.work / name / 'artifacts.zip'
        artifact_paths = block(PRODUCER.split('build-artifact:\n', 1)[1], 'artifacts', 2)
        with ZipFile(archive, 'w') as bundle:
            for pattern in re.findall(r'^- (.+)$', artifact_paths, re.M):
                for file in producer.glob(pattern):
                    bundle.write(file, file.relative_to(producer))
        consumer = self.work / name / 'consumer'
        with ZipFile(archive) as bundle:
            bundle.extractall(consumer)
        return consumer

    def preflight(self, checkout, **overrides):
        env = {'PATH': os.defpath, 'CI_PROJECT_DIR': str(checkout),
               'CLEANUP': 'true', 'GIT_STRATEGY': 'clone'} | overrides
        return subprocess.run(['bash', ROOT / '.gitlab/benchmarks/check-speedlab-artifact.sh'],
                              cwd=self.work, env=env, text=True, capture_output=True)

    def rejects(self, checkout, diagnostic, **overrides):
        result = self.preflight(checkout, **overrides)
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn(diagnostic, result.stderr)

    def test_two_downloads_on_same_branch(self):
        for pipeline in (101, 102):
            with self.subTest(pipeline=pipeline):
                payload = str(pipeline).encode()
                checkout = self.fixture(str(pipeline), payload)
                result = self.preflight(checkout)
                self.assertEqual(result.returncode, 0, result.stderr)
                path = result.stdout.strip().removeprefix('Speedlab: found same-pipeline artifact ')
                self.assertEqual(path, str(LIBS / RELEASE))
                with ZipFile(checkout / path) as jar:
                    self.assertEqual(jar.read('com/datadoghq/profiler/JavaProfiler.class'), payload)

    def test_release_and_snapshot_versions(self):
        for version in ('1.52.0', '1.52.0-SNAPSHOT'):
            with self.subTest(version=version):
                result = self.preflight(self.fixture(version, b'candidate', version))
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertTrue(result.stdout.strip().endswith(str(LIBS / f'ddprof-{version}.jar')))

    def test_missing_or_invalid_download(self):
        checkout = self.fixture('invalid', b'candidate')
        for value in ('', f'com.datadoghq:ddprof:{VERSION}\n' * 2,
                      f'com.datadoghq:other:{VERSION}\n', 'com.datadoghq:ddprof:1/../../wrong\n',
                      'com.datadoghq:ddprof:1.52\n', 'com.datadoghq:ddprof:1.52.0-feature\n',
                      # compute-version.sh keeps '+' from a branch name; Speedlab rejects that version.
                      'com.datadoghq:ddprof:1.52.0-feature+x-SNAPSHOT\n'):
            with self.subTest(value=value):
                (checkout / 'version.txt').write_text(value)
                self.rejects(checkout, 'Expected one com.datadoghq:ddprof:<version> coordinate')
        checkout = self.fixture('only-classifier', b'candidate')
        jar = checkout / LIBS / RELEASE
        jar.unlink()
        self.rejects(checkout, f'Missing or empty build-artifact JAR: {LIBS / RELEASE}')
        jar.touch()
        self.rejects(checkout, 'Missing or empty build-artifact JAR')
        jar.unlink()
        jar.symlink_to(f'ddprof-{VERSION}-debug.jar')
        self.rejects(checkout, 'Missing or empty build-artifact JAR')
        jar.unlink()
        jar.mkdir()
        (jar / 'entry').write_bytes(b'x')
        self.rejects(checkout, 'Missing or empty build-artifact JAR')
        metadata = checkout / 'version.txt'
        metadata.rename(checkout / 'other.txt')
        self.rejects(checkout, 'Missing build-artifact version.txt')
        metadata.symlink_to('other.txt')
        self.rejects(checkout, 'Missing build-artifact version.txt')
        metadata.unlink()
        metadata.mkdir()
        self.rejects(checkout, 'Missing build-artifact version.txt')

    def test_unsafe_job_settings(self):
        checkout = self.fixture('settings', b'candidate')
        self.rejects(checkout, 'CLEANUP must be true', CLEANUP='false')
        self.rejects(checkout, 'GIT_STRATEGY must be clone', GIT_STRATEGY='none')


if __name__ == '__main__':
    unittest.main()
