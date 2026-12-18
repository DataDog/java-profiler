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
CHILD = '.gitlab/benchmarks/speedlab-child.yml'
CONFIG = (ROOT / FRAGMENT).read_text()
SHARED = (ROOT / CHILD).read_text()
PARENT = (ROOT / '.gitlab-ci.yml').read_text()
COMMON = (ROOT / '.gitlab/common.yml').read_text()
PRODUCER = (ROOT / '.gitlab/build-deploy/.gitlab-ci.yml').read_text()
TRIGGER = '.speedlab-java-profiler-trigger'
BENCHMARK = '.speedlab-java-profiler-benchmark'
SUITES = {
    'petclinic-load': 'java-load-petclinic-ddprof',
    'petclinic-startup': 'java-startup-petclinic-ddprof',
    'dacapo-tomcat': 'java-dacapo-tomcat-tracing-ddprof',
}
VERSION = '1.52.0-feature-SNAPSHOT'
RELEASE = f'ddprof-lib-{VERSION}.jar'
OTHER_VERSION = '1.52.0-other-SNAPSHOT'
RELEASE_NAME = 'ddprof-lib-{}.jar'
LIBS = Path('ddprof-lib/build/libs')


def block(text, key, indent=0):
    """Read a block in the repository's indentation style, not arbitrary YAML."""
    prefix = ' ' * indent
    match = re.search(rf'^{prefix}{re.escape(key)}:\n((?:{prefix} +[^\n]+\n|\n)+)', text, re.M)
    if not match:
        raise AssertionError(f'No {key} block')
    return '\n'.join(line.strip() for line in match[1].splitlines()
                     if line.strip() and not line.lstrip().startswith('#'))


def job(text, name):
    """Return only the top-level mapping of one job, so a key lookup cannot reach the next job."""
    match = re.search(rf'^{re.escape(name)}:\n((?:[ #][^\n]*\n|\n)*)', text, re.M)
    if not match:
        raise AssertionError(f'No {name} job')
    return match[1]


def setting(text, name, key):
    return block(job(text, name), key, 2)


def local_includes(path):
    """Yield path and every file its top-level include: pulls in with local:, recursively."""
    text = (ROOT / path).read_text()
    yield path, text
    if re.search(r'^include:', text, re.M):
        for included in re.findall(r'^- local: (\S+)$', block(text, 'include'), re.M):
            yield from local_includes(included.lstrip('/'))


def matches(expression, variables):
    # Reject unsupported expressions rather than predicting GitLab behavior from them.
    for term in expression.split(' || '):
        match = re.fullmatch(r'\$(\w+)(?: (==|!=|=~) (.+))?', term)
        if not match:
            raise AssertionError(f'Unsupported rules expression term: {term!r}')
        name, operator, operand = match.groups()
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


def artifact_patterns():
    """Return the paths build-artifact archives, the only source of the preflight's inputs."""
    return re.findall(r'^- (.+)$', block(job(PRODUCER, 'build-artifact'), 'artifacts', 2), re.M)


def with_release_rules(rules):
    release = setting(COMMON, '.skip-on-release', 'rules')
    return rules.replace('- !reference [.skip-on-release, rules]', release)


class SpeedlabWiringTest(unittest.TestCase):
    def test_trigger_contract(self):
        self.assertIn('- benchmarks', block(PARENT, 'stages').splitlines())
        trigger = job(CONFIG, TRIGGER)
        for line in ('stage: benchmarks', 'interruptible: false'):
            self.assertIn(line, [row.strip() for row in trigger.splitlines()])
        self.assertEqual(block(trigger, 'needs', 2), '- job: build-artifact\nartifacts: false')
        self.assertEqual(block(trigger, 'variables', 2), 'PARENT_PIPELINE_ID: $CI_PIPELINE_ID')
        self.assertEqual(block(trigger, 'trigger', 2),
                         'strategy: depend\nforward:\nyaml_variables: true\npipeline_variables: false')
        self.assertEqual(set(re.findall(r'^(speedlab-java-profiler-[\w-]+):$', CONFIG, re.M)),
                         {f'speedlab-java-profiler-{workload}' for workload in SUITES})
        self.assertIn('python3 .gitlab/scripts/tests/test_speedlab.py', setting(PARENT, 'shell-unit-tests', 'script'))

    def test_each_trigger_runs_its_suite(self):
        # The suite is a literal in the child config the trigger names: no variable selects it.
        for workload, suite in SUITES.items():
            name = f'speedlab-java-profiler-{workload}'
            path = f'.gitlab/benchmarks/speedlab-child-{workload}.yml'
            with self.subTest(workload=workload):
                self.assertEqual(job(CONFIG, name).strip(),
                                 f'extends: {TRIGGER}\n  trigger:\n    include: {path}')
                child = (ROOT / path).read_text()
                self.assertEqual(block(child, 'include'), f'- local: {CHILD}')
                self.assertEqual(re.findall(r'^([\w.-]+):$', child, re.M), ['include', name])
                self.assertEqual(job(child, name).strip(),
                                 f"extends: {BENCHMARK}\n  before_script:\n"
                                 f"    - export SPEEDLAB_SUITE='suites/java/{suite}.yaml'\n"
                                 f'    - !reference [{BENCHMARK}, before_script]')

    def test_child_contract(self):
        benchmark = job(SHARED, BENCHMARK)
        for line in ('extends: .speedlab-sdk-benchmark', 'interruptible: false'):
            self.assertIn(line, [row.strip() for row in benchmark.splitlines()])
        self.assertEqual(block(benchmark, 'variables', 2), "CLEANUP: 'true'\nGIT_STRATEGY: clone")
        # Replaces the template's manual and SPEEDLAB_RUN rules: the parent's trigger is the gate.
        self.assertEqual(block(benchmark, 'rules', 2), '- when: on_success')
        self.assertEqual(block(SHARED, 'workflow'), 'rules:\n- if: \'$CI_PIPELINE_SOURCE == "parent_pipeline"\'')
        self.assertEqual(block(SHARED, 'stages'), '- speedlab-benchmarks')

    def test_source_pipeline_wiring(self):
        # The job downloads build-artifact from, and Speedlab records, the pipeline one variable names.
        needs = block(job(SHARED, BENCHMARK), 'needs', 2)
        variable = re.fullmatch(r'- pipeline: \$(\w+)\njob: build-artifact\nartifacts: true', needs)[1]
        script = block(job(SHARED, BENCHMARK), 'before_script', 2).splitlines()
        self.assertEqual(script[1], f'- export SPEEDLAB_SOURCE_PIPELINE_ID="${variable}"')
        self.assertEqual(block(job(CONFIG, TRIGGER), 'variables', 2), f'{variable}: $CI_PIPELINE_ID')

    def test_pins_and_parent_isolation(self):
        ref = re.fullmatch(r"- project: DataDog/apm-reliability/speedlab\nref: '([^']+)'\n"
                           r'file: /\.gitlab/ci-speedlab-template\.yml', block(SHARED, 'include'))[1]
        self.assertRegex(ref, r'^[0-9a-f]{40}$')
        self.assertEqual(block(job(SHARED, BENCHMARK), 'before_script', 2).splitlines(), [
            f"- export SPEEDLAB_REF='{ref}' SPEEDLAB_SDK=java-profiler SPEEDLAB_HOST_ENV_VARS=''",
            '- export SPEEDLAB_SOURCE_PIPELINE_ID="$PARENT_PIPELINE_ID"',
            '- bash "$CI_PROJECT_DIR/.gitlab/benchmarks/check-speedlab-artifact.sh"',
            '- !reference [.speedlab-sdk-benchmark, before_script]',
        ])
        parent = dict(local_includes('.gitlab-ci.yml'))
        self.assertIn(FRAGMENT, parent)
        for path, text in parent.items():
            with self.subTest(path=path):
                self.assertNotIn('apm-reliability/speedlab', text)
                self.assertNotRegex(text, r'(?m)^\s*- project:')

    def test_rule_matrix(self):
        rules = with_release_rules(setting(CONFIG, TRIGGER, 'rules'))
        # Scoped to build-artifact's own mapping: a missing rules: key fails here.
        producer = with_release_rules(setting(PRODUCER, 'build-artifact', 'rules'))
        manual = {'when': 'manual', 'allow_failure': 'true'}
        branch = dict(CI_COMMIT_BRANCH='feature', CI_PIPELINE_SOURCE='push')
        for source in ('push', 'web'):
            env = branch | {'CI_PIPELINE_SOURCE': source}
            with self.subTest(env=env):
                self.assertEqual(outcome(rules, env), manual)
                self.assertEqual(outcome(producer, env), {'when': 'on_success'})
        for override in (
            {'CI_COMMIT_BRANCH': 'release/1.52'}, {'CI_COMMIT_TAG': 'v_1.52.0'},
            {'CI_COMMIT_BRANCH': 'mq-working-branch-main'},
            *({'CI_PIPELINE_SOURCE': source} for source in
              ('schedule', 'merge_request_event', 'pipeline', 'trigger', 'parent_pipeline', 'api')),
            *({'CI_PIPELINE_SOURCE': 'web', variable: '1'} for variable in
              ('JDK_VERSION', 'DEBUG_LEVEL', 'HASH', 'DOWNSTREAM')),
        ):
            with self.subTest(override=override):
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
        # build-artifact's ddprof-*.jar glob can also collect these near-misses; they sort before or
        # around the release JAR, so a glob or first-match selector would pick one.
        decoys = [(f'ddprof-{version}.jar', b'decoy'), (f'ddprof-lib-{version}-debug.jar', b'decoy'),
                  (f'ddprof-lib-{version}-sources.jar', b'decoy'), (f'ddprof-lib-{OTHER_VERSION}.jar', b'decoy')]
        for filename, payload in [*decoys, (RELEASE_NAME.format(version), content)]:
            with ZipFile(producer / LIBS / filename, 'w') as jar:
                jar.writestr('com/datadoghq/profiler/JavaProfiler.class', payload)
                jar.writestr('META-INF/native-libs/linux-x64/libjavaProfiler.so', payload)
        # Model extraction into an empty runner checkout using the actual producer paths.
        archive = self.work / name / 'artifacts.zip'
        with ZipFile(archive, 'w') as bundle:
            for pattern in artifact_patterns():
                for file in producer.glob(pattern):
                    bundle.write(file, file.relative_to(producer))
        consumer = self.work / name / 'consumer'
        with ZipFile(archive) as bundle:
            bundle.extractall(consumer)
        return consumer

    def preflight(self, checkout, **overrides):
        env = {'PATH': os.defpath, 'CI_PROJECT_DIR': str(checkout),
               'CLEANUP': 'true', 'GIT_STRATEGY': 'clone'} | overrides
        env = {key: value for key, value in env.items() if value is not None}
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

    def test_no_tracked_file_at_artifact_paths(self):
        # A tracked file there would reach the fresh clone even when build-artifact assembled nothing.
        patterns = artifact_patterns()
        self.assertIn('version.txt', patterns)
        tracked = subprocess.run(['git', '-C', ROOT, 'ls-files', '--', *patterns],
                                 text=True, capture_output=True, check=True).stdout
        self.assertEqual(tracked, '')

    def test_release_and_snapshot_versions(self):
        for version in ('1.52.0', '1.52.0-SNAPSHOT', '1.52.0-rc.1-SNAPSHOT', '1.52.0-a_b-c-SNAPSHOT'):
            with self.subTest(version=version):
                result = self.preflight(self.fixture(version, b'candidate', version))
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertTrue(result.stdout.strip().endswith(str(LIBS / RELEASE_NAME.format(version))))
        checkout = self.fixture('no-final-newline', b'candidate')
        (checkout / 'version.txt').write_text(f'com.datadoghq:ddprof:{VERSION}')
        result = self.preflight(checkout)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_missing_or_invalid_download(self):
        checkout = self.fixture('invalid', b'candidate')
        for value in ('', f'com.datadoghq:ddprof:{VERSION}\n' * 2,
                      f'com.datadoghq:other:{VERSION}\n', 'com.datadoghq:ddprof:1/../../wrong\n',
                      'com.datadoghq:ddprof:1.52\n', 'com.datadoghq:ddprof:1.52.0-feature\n',
                      'com.datadoghq:ddprof:1x52.0\n', 'com.datadoghq:ddprof:1.52x0\n',
                      # compute-version.sh keeps '+' from a branch name; Speedlab rejects that version.
                      'com.datadoghq:ddprof:1.52.0-feature+x-SNAPSHOT\n'):
            with self.subTest(value=value):
                (checkout / 'version.txt').write_text(value)
                self.rejects(checkout, 'Expected one com.datadoghq:ddprof:<version> coordinate')
        checkout = self.fixture('only-decoys', b'candidate')
        jar = checkout / LIBS / RELEASE
        jar.unlink()
        self.rejects(checkout, f'Missing or empty build-artifact JAR: {LIBS / RELEASE}')
        jar.touch()
        self.rejects(checkout, 'Missing or empty build-artifact JAR')
        jar.unlink()
        jar.symlink_to(f'ddprof-{VERSION}.jar')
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
        self.rejects(checkout, 'CI_PROJECT_DIR is required', CI_PROJECT_DIR=None)


if __name__ == '__main__':
    unittest.main()
