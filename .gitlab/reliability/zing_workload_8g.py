# Copyright 2026, Datadog, Inc.

"""Run a single workload with the exact baseline artifact and measure its cgroup."""

import hashlib
import os
from pathlib import Path
import platform
import re
import subprocess
from threading import Event, Thread
from urllib.request import Request, urlopen


JAR = Path('ddprof-stresstest/build/libs/chaos.jar')
JAR_SHA = 'fd343ed240874abf697a10b8c3d5ec1b923c625689c495799cb170d359801417'
LIMIT = 8 * 1024**3
HARNESS = ('.gitlab/reliability/chaos_check.sh', '--require-chaos-jar', '120', 'profiler+tracer', 'tcmalloc')


def fetch_jar(jar, api, project, token, open_url=urlopen):
    request = Request(f'{api}/projects/{project}/jobs/2424644972/artifacts/{JAR}')
    # GitLab may redirect to storage; keep the job token on the initial request.
    request.add_unredirected_header('JOB-TOKEN', token)
    with open_url(request, timeout=30) as response:
        payload = response.read(1024**2)
    if hashlib.sha256(payload).hexdigest() != JAR_SHA:
        raise ValueError('Baseline chaos JAR checksum mismatch')
    jar.parent.mkdir(parents=True, exist_ok=True)
    jar.write_bytes(payload)
    print(f'baseline_jar_sha256={JAR_SHA}', flush=True)


def memory_files(root, membership, pid):
    """Find the runner's memory cgroup without trusting an enclosing host limit."""
    for line in membership.splitlines():
        hierarchy, controllers, path = line.split(':', 2)
        if 'memory' in controllers.split(','):
            base = root / 'memory'
            names = ('memory.limit_in_bytes', 'memory.usage_in_bytes', 'memory.max_usage_in_bytes')
        elif hierarchy == '0' and not controllers:
            base = root
            names = ('memory.max', 'memory.current', 'memory.peak')
        else:
            continue
        relative = Path(path.lstrip('/'))
        if '..' in relative.parts:
            continue
        for candidate in (base / relative, base):
            procs = candidate / 'cgroup.procs'
            limit = candidate / names[0]
            if limit.is_file() and procs.is_file() and str(pid) in procs.read_text().split():
                return tuple(candidate / name for name in names)
    raise ValueError('No runner memory cgroup found for this process')


def complete(log):
    starts = set(re.findall(r'^\[chaos\] antagonist started: ([\w-]+)$', log, re.MULTILINE))
    return (len(starts) == 13 and '[chaos] starting duration=PT2M ' in log
            and '[chaos] completed cleanly' in log
            and any(int(value) >= 120 for value in re.findall(r'^RC=0 \(elapsed (\d+)s of 120s requested\)$', log, re.MULTILINE)))


def run(limit_file, current, peak, run_harness=subprocess.run):
    if limit_file.read_text().strip() != str(LIMIT):
        raise ValueError('Runner did not admit exactly 8 GiB; no workload started')
    print(f'cgroup_limit_B={LIMIT}', flush=True)

    def sample():
        high = peak.read_text().strip() if peak.exists() else 'unavailable'
        print(f'cgroup_current_B={current.read_text().strip()} cgroup_peak_B={high}', flush=True)

    def sample_until_done():
        while not stop.wait(5):
            sample()

    stop = Event()
    sample()
    sampler = Thread(target=sample_until_done, daemon=True)
    sampler.start()
    try:
        with Path('out.log').open('wb') as out, Path('err.log').open('wb') as err:
            status = run_harness(HARNESS, stdout=out, stderr=err).returncode
    finally:
        stop.set()
        sampler.join()
        sample()
    if status != 0 or not complete(Path('out.log').read_text(errors='replace')):
        print('No verified clean 120-second workload completion. See job artifacts.', flush=True)
        return 1
    print('Verified clean 120-second workload completion with 13 antagonists.', flush=True)
    return 0


def main():
    if platform.machine() != 'aarch64':
        raise ValueError('Experiment requires a native aarch64 runner')
    files = memory_files(Path('/sys/fs/cgroup'), Path('/proc/self/cgroup').read_text(), os.getpid())
    try:
        fetch_jar(JAR, os.environ['CI_API_V4_URL'], os.environ['CI_PROJECT_ID'], os.environ['CI_JOB_TOKEN'])
    except OSError:
        raise SystemExit('Could not read the original chaos JAR from job 2424644972') from None
    return run(*files)


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except ValueError as error:
        raise SystemExit(str(error)) from None
