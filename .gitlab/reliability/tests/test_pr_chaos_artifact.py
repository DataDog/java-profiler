# Copyright 2026, Datadog, Inc.
"""Exercise the PR chaos artifact DAG and job scripts without GitLab or a JVM."""

import itertools
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from textwrap import dedent
import unittest
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[3]
CHILD_PATH = '.gitlab/reliability/pr-child.gitlab-ci.yml'
JAR = Path('ddprof-stresstest/build/libs/chaos.jar')
CONFIGS = ['profiler', 'profiler+tracer']
ALLOCATORS = ['gmalloc', 'jemalloc', 'tcmalloc']
JDKS = ['21.0.3-tem', '25.0.3-tem', '21-zing']
ARCHES = {'amd64': ('amd64', '$BENCHMARK_IMAGE_AMD64'),
          'aarch64': ('arm64', '$BENCHMARK_IMAGE_ARM64')}
ARTIFACT_REASON = 'Required chaos.jar artifact is missing or empty'


def fields(text):
    """Read one level of repository-style CI keys; leave values as source text."""
    result = {}
    for key, scalar, block in re.findall(r'^([.\w:-]+):(?: +([^\n]+))?\n((?:[ \t]+[^\n]*\n|\n)*)', text + '\n', re.M):
        if key in result:
            raise AssertionError(f'Duplicate CI key: {key}')
        result[key] = scalar or dedent(block).strip('\n')
    return result


def load(path):
    return fields((ROOT / path).read_text())


PARENT = load('.gitlab-ci.yml')
CHILD = load(CHILD_PATH)
BUILD_DEPLOY = '.gitlab/build-deploy/.gitlab-ci.yml'
SCHEDULED = load(BUILD_DEPLOY)
COMMON = load('.gitlab/common.yml')


def script_steps(block):
    if block in ('', '[]'):
        return
    first, *steps = re.split(r'^- ', block, flags=re.M)
    if first or not steps:
        raise AssertionError('Expected a CI script sequence')
    for step in steps:
        reference = re.fullmatch(r'!reference \[(\.[\w-]+), script\]\s*', step)
        if reference:
            yield from script_steps(fields(COMMON[reference[1]])['script'])
        else:
            yield dedent(step[2:]) if step.startswith('|\n') else step


def run_script(job, cwd, **overrides):
    # Execute the production commands, including the template shared with scheduled builds.
    config = fields(job)
    script = '\n'.join([*script_steps(config.get('before_script', '')), *script_steps(config['script'])])
    env = {key: value for key, value in os.environ.items() if key in ('PATH', 'TMPDIR')}
    return subprocess.run(['bash', '-eo', 'pipefail', '-c', script],
                          cwd=cwd, env=env | overrides, capture_output=True, text=True, timeout=20)


class ChaosDagTest(unittest.TestCase):
    def test_bridge_only_loads_chaos_producer_for_opt_in(self):
        generator = PARENT['generate-reliability-child-pipeline']
        bridge = PARENT['run-reliability-tests']
        rules = dedent('''\
            - if: '$CI_PIPELINE_SOURCE == "schedule"'
              when: never
            - if: '$JDK_VERSION != null || $DEBUG_LEVEL != null || $HASH != null || $DOWNSTREAM != null'
              when: never
            - when: on_success
        ''').strip()
        self.assertEqual(fields(generator)['rules'], rules)
        self.assertEqual(fields(bridge)['rules'], rules)
        self.assertEqual(fields(generator)['needs'], '- job: prepare:start\n  artifacts: true')
        bridge_needs = [line for line in fields(bridge)['needs'].splitlines() if not line.lstrip().startswith('#')]
        self.assertEqual('\n'.join(bridge_needs), dedent('''\
            - job: generate-reliability-child-pipeline
              artifacts: true
            - job: prepare:start
              artifacts: true
            - job: deploy-artifact
              artifacts: false
              optional: true
        ''').strip())
        self.assertEqual(fields(bridge)['trigger'], dedent('''\
            include:
              - artifact: generated-reliability.yml
                job: generate-reliability-child-pipeline
            strategy: depend
            forward:
              yaml_variables: true
              pipeline_variables: true
        ''').strip())
        self.assertIn('- generated-reliability.yml', fields(fields(generator)['artifacts'])['paths'].splitlines())
        for flag in ('true', 'false', ''):
            with self.subTest(opt_in=flag), tempfile.TemporaryDirectory() as tmp:
                child = Path(tmp, CHILD_PATH)
                child.parent.mkdir(parents=True)
                shutil.copyfile(ROOT / CHILD_PATH, child)
                result = run_script(generator, tmp, RUN_RELIABILITY=flag)
                self.assertEqual(result.returncode, 0, result.stderr)
                generated = Path(tmp, 'generated-reliability.yml').read_text()
                if flag == 'true':
                    self.assertEqual(generated, child.read_text())
                else:
                    self.assertEqual(set(fields(generated)), {'skip-reliability'})

    def test_one_child_producer_uses_the_existing_build_image_and_proxy(self):
        variables = fields(fields(PARENT['run-reliability-tests'])['variables'])
        self.assertIn(f'- local: {BUILD_DEPLOY}', PARENT['include'].splitlines())
        self.assertEqual(variables['RELIABILITY_CHAOS_BUILD_IMAGE'], '"$BUILD_IMAGE_X64_GLIBC"')
        self.assertEqual(variables['RELIABILITY_CHAOS_MAVEN_PROXY'], '"$MAVEN_REPOSITORY_PROXY"')
        self.assertIn('MAVEN_REPOSITORY_PROXY', fields(PARENT['variables']))
        scheduled = fields(SCHEDULED['chaos:build'])
        self.assertEqual(scheduled, {
            'extends': '.chaos-build', 'stage': 'stresstest',
            'needs': '- job: prepare:start\n  artifacts: false',
            'rules': '- if: \'$CI_PIPELINE_SOURCE == "schedule"\'\n  when: always\n- when: never',
        })
        shared = fields(COMMON['.chaos-build'])
        self.assertEqual(shared['image'], '${BUILD_IMAGE_X64_GLIBC}')
        self.assertIn('@sha256:', fields(SCHEDULED['variables'])['BUILD_IMAGE_X64_GLIBC'])
        self.assertEqual(shared['extends'].splitlines(), ['- .retry-config', '- .cache-config-pull'])
        self.assertEqual(json.loads(shared['tags']), ['arch:amd64'])
        self.assertEqual(fields(shared['artifacts']), {'paths': f'- {JAR}', 'expire_in': '1 day'})
        self.assertEqual(CHILD['include'].splitlines(), [
            '- local: .gitlab/common.yml', '- local: .gitlab/benchmarks/images.yml',
        ])
        producers = [name for name, job in CHILD.items() if fields(job).get('extends') == '.chaos-build']
        self.assertEqual(producers, ['chaos:build'])
        producer = fields(CHILD['chaos:build'])
        self.assertEqual(producer['image'], '$RELIABILITY_CHAOS_BUILD_IMAGE')
        self.assertEqual(producer['needs'], '[]')
        self.assertEqual(producer['script'].splitlines()[0], '- !reference [.chaos-build, script]')
        for unshared in ('parallel', 'allow_failure', 'artifacts', 'tags', 'cache', 'retry'):
            self.assertNotIn(unshared, producer)
        stages = CHILD['stages'].splitlines()
        self.assertLess(stages.index(f'- {producer["stage"]}'), stages.index('- test'))
        self.assertNotIn('CHAOS_JDK', CHILD['chaos:build'])
        self.assertIn('- python3 .gitlab/reliability/tests/test_pr_chaos_artifact.py',
                      fields(PARENT['shell-unit-tests'])['script'].splitlines())

    def test_only_both_chaos_matrices_consume_the_producer(self):
        version = '- job: get-versions\n  artifacts: true'
        chaos = fields(CHILD['.reliability_chaos_pr_job'])
        self.assertEqual(chaos['needs'], f'{version}\n- job: chaos:build\n  artifacts: true')
        self.assertEqual(chaos['rules'], '- when: on_success')
        self.assertEqual(fields(chaos['parallel'])['matrix'],
                         f'- CONFIG: {json.dumps(CONFIGS)}\n  ALLOCATOR: {json.dumps(ALLOCATORS)}\n  CHAOS_JDK: {json.dumps(JDKS)}')
        self.assertEqual(fields(CHILD['.reliability_pr_job'])['needs'], version)
        self.assertEqual(fields(CHILD['get-versions']), {'extends': '.get-versions', 'needs': '[]'})
        get_versions = fields(load('.gitlab/common.yml')['.get-versions'])
        self.assertEqual(fields(get_versions['artifacts'])['reports'], 'dotenv: build.env')
        self.assertEqual([name for name, job in CHILD.items()
                          if re.search(r'^- (?:job: )?chaos:build$', fields(job).get('needs', ''), re.M)],
                         ['.reliability_chaos_pr_job'])
        for arch, (tag, image) in ARCHES.items():
            with self.subTest(arch=arch):
                self.assertEqual(fields(CHILD[f'reliability-chaos-{arch}']), {
                    'extends': '.reliability_chaos_pr_job', 'tags': f'["arch:{tag}"]', 'image': image,
                    'variables': f'ARCH: {arch}',
                })
                reliability = fields(CHILD[f'reliability-{arch}'])
                self.assertEqual(reliability['extends'], '.reliability_pr_job')
                self.assertNotIn('needs', reliability)


class ChaosJobScriptTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)
        self.fixture = self.work / 'workload.jar'
        with ZipFile(self.fixture, 'w') as archive:
            archive.writestr('META-INF/MANIFEST.MF', 'Manifest-Version: 1.0\n')

    @staticmethod
    def executable(path, body):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('#!/usr/bin/env bash\nset -eu\n' + body + '\n')
        path.chmod(0o755)

    def build(self, java_home, output, task_exit='0'):
        repo = Path(tempfile.mkdtemp(dir=self.work))
        default = repo / '.sdkman/candidates/java/current'
        image_java = repo / 'image-java'
        for jdk in (default, image_java):
            self.executable(jdk / 'bin/java', 'exit 0')
        self.executable(repo / 'gradlew', f'''
[[ "$*" == ':ddprof-stresstest:chaosJar -q' ]]
[[ "$JAVA_HOME" == "$EXPECTED_JAVA_HOME" ]]
[[ "$ORG_GRADLE_PROJECT_mavenRepositoryProxy" == "$RELIABILITY_CHAOS_MAVEN_PROXY" ]]
echo build >> build.calls
case "$OUTPUT" in
  present) mkdir -p '{JAR.parent}'; cp "$FIXTURE" '{JAR}' ;;
  empty) mkdir -p '{JAR.parent}'; : > '{JAR}' ;;
  directory) mkdir -p '{JAR}' ;;
  missing) ;;
esac
exit "$TASK_EXIT"
''')
        jdk = {'image': str(image_java), 'invalid': str(repo / 'invalid'), 'unset': ''}[java_home]
        result = run_script(CHILD['chaos:build'], repo, HOME=str(repo), JAVA_HOME=jdk,
                            EXPECTED_JAVA_HOME=str(image_java if java_home == 'image' else default),
                            RELIABILITY_CHAOS_MAVEN_PROXY='https://build-proxy.invalid/',
                            OUTPUT=output, FIXTURE=str(self.fixture), TASK_EXIT=task_exit)
        self.assertEqual((repo / 'build.calls').read_text(), 'build\n', result.stderr)
        return result, repo / JAR

    def test_build_uses_image_jdk_or_sdkman_default_and_publishes_exact_jar(self):
        for java_home in ('image', 'invalid', 'unset'):
            with self.subTest(java_home=java_home):
                result, jar = self.build(java_home, 'present')
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(jar.read_bytes(), self.fixture.read_bytes())

    def test_build_requires_nonempty_regular_jar_even_if_gradle_succeeds(self):
        for output in ('missing', 'empty', 'directory'):
            with self.subTest(output=output):
                result, _ = self.build('image', output)
                self.assertEqual(result.returncode, 1)
                self.assertIn('FAIL:chaosJar did not produce a nonempty chaos.jar', result.stderr)

    def test_build_cannot_publish_after_gradle_fails(self):
        result, jar = self.build('image', 'present', task_exit='23')
        self.assertTrue(jar.is_file())
        self.assertEqual(result.returncode, 23, result.stderr)

    def cell(self, arch, artifact=None, source='parent_pipeline', *, directory=False, caller='pr'):
        repo = Path(tempfile.mkdtemp(dir=self.work))
        for script in ('.gitlab/reliability/chaos_check.sh', 'utils/run-chaos-harness.sh'):
            target = repo / script
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / script, target)
        if directory:
            (repo / JAR).mkdir(parents=True)
        elif artifact is not None:
            (repo / JAR).parent.mkdir(parents=True)
            (repo / JAR).write_bytes(artifact)
        self.executable(repo / 'gradlew', f'''
[[ "$*" == ':ddprof-stresstest:chaosJar -q --no-daemon' ]]
echo inline > gradle.calls
mkdir -p '{JAR.parent}'
cp "$FIXTURE" '{JAR}'
''')
        work = repo / 'work'
        work.mkdir()
        (work / 'dd-java-agent.jar').touch()
        ddprof = repo / 'ddprof-lib/build/libs/ddprof-test-SNAPSHOT.jar'
        ddprof.parent.mkdir(parents=True)
        ddprof.touch()
        self.executable(repo / 'utils/install-zing.sh', '''
[[ "$*" == '--version=21 --dest=/opt/jdk-21-zing' ]]
echo install > zing.calls
printf '%s\n' "$PWD/zing"
''')
        self.executable(repo / 'utils/patch-dd-java-agent.sh', '''
[[ "$DDPROF_JAR" == "$PWD/ddprof-lib/build/libs/ddprof-test-SNAPSHOT.jar" ]]
[[ "$DD_AGENT_JAR" == "$CHAOS_WORK_DIR/dd-java-agent.jar" ]]
touch "$OUTPUT_JAR"
''')
        self.executable(repo / 'zing/bin/java', f'''
if [[ "$*" == '-version' ]]; then
  echo 'openjdk version "21.0.9.0.101"' >&2
  exit 0
fi
[[ "$JAVA_HOME" == "$PWD/zing" && "$MALLOC_CHECK_" == 3 ]]
[[ " $* " == *" -javaagent:$CHAOS_WORK_DIR/dd-java-agent-patched.jar "* ]]
[[ " $* " == *" -Ddd.trace.enabled=true "* ]]
[[ " $* " == *" -XX:ErrorFile=$PWD/hs_err.log "* ]]
[[ " $* " == *" -jar $PWD/{JAR} --duration 120s "* ]]
cmp "$FIXTURE" "$PWD/{JAR}"
echo "$ARCH" > workload.calls
''')
        self.executable(repo / 'bin/timeout', '[[ "$1" == 420 ]]; shift; exec "$@"')
        self.executable(repo / 'bin/ldd', 'echo "ldd (fixture glibc) 2.28"')
        # Never touch the harness's global cleanup path or use network tools in the fixture.
        self.executable(repo / 'bin/rm', '[[ "$*" == "-rf /tmp/ddprof_root" ]] || exec /bin/rm "$@"')
        for cmd in ('curl', 'mvn', 'wget', 'java'):
            self.executable(repo / 'bin' / cmd, f'echo "unexpected {cmd}" >> unexpected.calls; exit 99')
        pr = CHILD['.reliability_chaos_pr_job']
        runtime = json.loads(fields(fields(pr)['variables'])['RUNTIME'])
        job = {
            'pr': pr,
            'schedule': load('.gitlab/reliability/.gitlab-ci.yml')['.reliability_chaos_job'],
            'local': 'script:\n  - .gitlab/reliability/chaos_check.sh "$RUNTIME" "$CONFIG" "$ALLOCATOR"',
        }[caller]
        env = {} if source is None else {'CI_PIPELINE_SOURCE': source}
        result = run_script(job, repo, CHAOS_JDK='21-zing',
                            ARCH=arch, ALLOCATOR='gmalloc', CONFIG='profiler+tracer', RUNTIME=runtime,
                            PATH=f"{repo / 'bin'}:{os.environ['PATH']}", FIXTURE=str(self.fixture),
                            CHAOS_WORK_DIR=str(work), **env)
        self.assertFalse((repo / 'unexpected.calls').exists())
        return result, repo

    def test_invalid_artifact_fails_before_harness_on_both_arches(self):
        invalid = [(None, False), (b'', False), (None, True)]
        for arch, (artifact, directory), source in itertools.product(ARCHES, invalid, ('parent_pipeline', None)):
            with self.subTest(arch=arch, artifact=artifact, directory=directory, source=source):
                result, repo = self.cell(arch, artifact, source=source, directory=directory)
                self.assertEqual(result.returncode, 1, result.stderr)
                self.assertEqual((repo / 'err.log').read_text(), f'FAIL:{ARTIFACT_REASON}\n')
                self.assertEqual((repo / 'out.log').read_text(), '')
                self.assertEqual((repo / 'build.env').read_text(),
                                 f'REASON_profiler_tracer_gmalloc_{arch}_21_zingXchaos={ARTIFACT_REASON}\n'
                                 f'CHAOS_RESULT_profiler_tracer_gmalloc_{arch}_21_zingXchaos=fail\n')
                for calls in ('zing.calls', 'gradle.calls', 'workload.calls'):
                    self.assertFalse((repo / calls).exists(), calls)

    def test_both_arches_launch_the_existing_workload_on_zing_without_gradle(self):
        build, jar = self.build('image', 'present')
        self.assertEqual(build.returncode, 0, build.stderr)
        for arch in ARCHES:
            with self.subTest(arch=arch):
                result, repo = self.cell(arch, jar.read_bytes())
                self.assertEqual(result.returncode, 0, (repo / 'err.log').read_text())
                self.assertEqual((repo / 'zing.calls').read_text(), 'install\n')
                self.assertEqual((repo / 'workload.calls').read_text(), f'{arch}\n')
                self.assertFalse((repo / 'gradle.calls').exists())
                self.assertEqual((repo / 'build.env').read_text(),
                                 f'CHAOS_RESULT_profiler_tracer_gmalloc_{arch}_21_zingXchaos=pass\n')

    def test_inline_fallback_still_works_outside_pr_child(self):
        for caller, source in (('schedule', 'schedule'), ('local', None), ('local', 'parent_pipeline')):
            with self.subTest(caller=caller, source=source):
                result, repo = self.cell('amd64', source=source, caller=caller)
                stderr = result.stderr if caller == 'local' else (repo / 'err.log').read_text()
                self.assertEqual(result.returncode, 0, stderr)
                self.assertEqual((repo / 'gradle.calls').read_text(), 'inline\n')
                self.assertEqual((repo / 'workload.calls').read_text(), 'amd64\n')

    def test_chaos_summary_marks_skipped_cells_as_missing_not_passed(self):
        summary = CHILD['chaos:summary']
        self.assertEqual(fields(summary)['rules'], '- when: always')
        self.assertEqual(fields(summary)['needs'],
                         '\n'.join(f'- job: reliability-chaos-{arch}\n  artifacts: true' for arch in ARCHES))
        result_keys = [f'{cfg.replace("+", "_")}_{alloc}_{arch}_{jdk.replace("-", "_").replace(".", "_")}Xchaos'
                       for cfg, alloc, arch, jdk in itertools.product(CONFIGS, ALLOCATORS, ARCHES, JDKS)]
        skipped, failed, *passed = result_keys
        result = run_script(summary, self.work,
                            **{f'CHAOS_RESULT_{key}': 'pass' for key in passed},
                            **{f'CHAOS_RESULT_{failed}': 'fail', f'REASON_{failed}': ARTIFACT_REASON})
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual((self.work / 'build.env').read_text().splitlines(), [
            f'REASON_{failed}={ARTIFACT_REASON}',
            f'REASON_{skipped}=No outcome. Check chaos:build and the cell logs.',
        ])
        self.assertIn('recorded as failures', result.stdout)


if __name__ == '__main__':
    unittest.main()
