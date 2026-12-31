# Copyright 2026, Datadog, Inc.

"""Run a single workload with the exact baseline artifact and measure its cgroup."""

from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import platform
import re
import subprocess
from threading import Event, Thread
from urllib.request import Request, urlopen

from zing_jvm_evidence import Milestones, PROBE_CEILING_B, PROBE_THRESHOLDS_B, emit, nmt_snapshot


JAR = Path('ddprof-stresstest/build/libs/chaos.jar')
JAR_SHA = 'fd343ed240874abf697a10b8c3d5ec1b923c625689c495799cb170d359801417'
LIMIT = 8 * 1024**3
HARNESS = ('.gitlab/reliability/chaos_check.sh', '--require-chaos-jar', '120', 'profiler+tracer', 'tcmalloc')
V2_STATS = ('anon', 'file', 'shmem', 'inactive_file', 'file_dirty', 'file_writeback', 'kernel', 'slab', 'sock')
V1_STATS = ('total_rss', 'total_cache', 'total_inactive_file', 'total_dirty', 'total_writeback', 'total_swap')
RSS_FIELDS = ('VmRSS', 'RssAnon', 'RssFile', 'RssShmem')


def fetch_artifact(target, api, project, token, job, artifact, sha, max_bytes, open_url=urlopen):
    request = Request(f'{api}/projects/{project}/jobs/{job}/artifacts/{artifact}')
    # GitLab may redirect to storage; keep the job token on the initial request.
    request.add_unredirected_header('JOB-TOKEN', token)
    with open_url(request, timeout=30) as response:
        payload = response.read(max_bytes + 1)
    if len(payload) > max_bytes or hashlib.sha256(payload).hexdigest() != sha:
        raise ValueError(f'Baseline job {job} artifact size or checksum mismatch')
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(payload)


def fetch_jar(jar, api, project, token, open_url=urlopen):
    fetch_artifact(jar, api, project, token, 2424644972, JAR, JAR_SHA, 1024**2, open_url)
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


def read_text(path):
    try:
        return path.read_text(errors='replace')
    except OSError:
        return ''


def selected_counters(text, keys):
    """Return only named decimal counters; absence is not a zero."""
    return {k: int(v) for k, v in re.findall(r'^(\w+)\s+(\d+)$', text, re.MULTILINE) if k in keys}


def process_rss(group, proc, workload_pids=None):
    """Sum RSS by fixed roles for visible cgroup members; shared pages may repeat."""
    members = read_text(group / 'cgroup.procs')
    roles = {}
    missing = 0
    for pid in dict.fromkeys(members.split()):
        if not pid.isdecimal():
            continue
        status = read_text(proc / pid / 'status')
        rss = {k: int(v) * 1024 for k, v in re.findall(r'^(\w+):\s*(\d+) kB$', status, re.MULTILINE)
               if k in RSS_FIELDS}
        if not rss:
            missing += 1
            continue
        role = 'other'
        if re.search(r'^Name:\s*java$', status, re.MULTILINE):
            role = 'java_other'
            try:
                with (proc / pid / 'cmdline').open('rb') as args:
                    argv = args.read(65536).split(b'\0')
            except OSError:
                argv = []
                role = 'java_unclassified'
            if any(flag == b'-jar' and target.endswith(b'/chaos.jar') for flag, target in zip(argv, argv[1:])):
                role = 'chaos_jvm'
                if workload_pids is not None:
                    workload_pids.append(pid)
        totals = roles.setdefault(role, {'processes': 0})
        totals['processes'] += 1
        for key, value in rss.items():
            totals[key + '_sum_B'] = totals.get(key + '_sum_B', 0) + value
    return {'rss_by_role': roles, 'unreadable_or_exited_processes': missing, 'procs_readable': bool(members)}


def memory_detail(current_file, current, peak, proc, workload_pids=None):
    """Keep overlapping cgroup counters separate, alongside non-additive process RSS."""
    group = current_file.parent
    v2 = current_file.name == 'memory.current'
    stat = selected_counters(read_text(group / 'memory.stat'), V2_STATS if v2 else V1_STATS)
    events = selected_counters(read_text(group / ('memory.events' if v2 else 'memory.oom_control')),
                               ('max', 'oom', 'oom_kill', 'oom_group_kill', 'under_oom'))
    pressure = {k: int(v) for k, v in re.findall(r'^(some|full) [^\n]*\btotal=(\d+)$',
                                               read_text(group / 'memory.pressure'), re.MULTILINE)}
    return {'current_B': current, 'peak_B': peak, 'stat_B': stat, 'events': events,
            'stall_total_us': pressure, **process_rss(group, proc, workload_pids)}


def complete(log):
    starts = set(re.findall(r'^\[chaos\] antagonist started: ([\w-]+)$', log, re.MULTILINE))
    return (len(starts) == 13 and '[chaos] starting duration=PT2M ' in log
            and '[chaos] completed cleanly' in log
            and any(int(value) >= 120 for value in re.findall(r'^RC=0 \(elapsed (\d+)s of 120s requested\)$', log, re.MULTILINE)))


def run(limit_file, current, peak, run_harness=subprocess.run, *, command=HARNESS,
        verify=complete, workload='120-second workload', limit=LIMIT, observe=None):
    if limit_file.read_text().strip() != str(limit):
        raise ValueError(f'Runner did not admit exactly {limit // 1024**3} GiB; no workload started')
    print(f'cgroup_limit_B={limit}', flush=True)

    proc = Path('/proc')
    milestones = Milestones()
    out_file, err_file = Path('out.log'), Path('err.log')
    pending = None
    attempt = 0

    def sample(executor=None):
        nonlocal pending, attempt
        used = read_text(current).strip()
        high = read_text(peak).strip()
        used, high = (int(value) if value.isdecimal() else None for value in (used, high))
        pids = []
        detail = memory_detail(current, used, high, proc, pids)
        emit('memory_sample', detail)
        marks = milestones.flush(out_file)
        milestones.flush(err_file)
        if observe is not None:
            observe(proc, pids, marks, detail)
        if pending is not None and pending.done():
            emit('jvm_nmt', {'probe': attempt, **pending.result()})
            pending = None
        # The probe uses a separate thread so a slow JVM attach cannot delay milestones.
        if (limit == LIMIT and executor and pending is None and attempt < len(PROBE_THRESHOLDS_B)
                and len(pids) == 1 and used is not None and PROBE_THRESHOLDS_B[attempt] <= used < PROBE_CEILING_B):
            attempt += 1
            pending = executor.submit(nmt_snapshot, proc, pids[0], current)

    def sample_until_done(executor):
        while not stop.wait(1 if observe is not None else 5):
            sample(executor)

    stop = Event()
    sample()
    with ThreadPoolExecutor(max_workers=1) as executor:
        sampler = Thread(target=sample_until_done, args=(executor,), daemon=True)
        sampler.start()
        try:
            with out_file.open('wb') as out, err_file.open('wb') as err:
                status = run_harness(command, stdout=out, stderr=err).returncode
        finally:
            stop.set()
            sampler.join()
    sample()
    if status != 0 or not verify(Path('out.log').read_text(errors='replace')):
        print(f'No verified clean {workload} completion.', flush=True)
        return 1
    print(f'Verified clean {workload} completion.', flush=True)
    return 0


def prepare_runtime():
    if platform.machine() != 'aarch64':
        raise ValueError('Experiment requires a native aarch64 runner')
    files = memory_files(Path('/sys/fs/cgroup'), Path('/proc/self/cgroup').read_text(), os.getpid())
    try:
        fetch_jar(JAR, os.environ['CI_API_V4_URL'], os.environ['CI_PROJECT_ID'], os.environ['CI_JOB_TOKEN'])
    except OSError:
        raise SystemExit('Could not read the original chaos JAR from job 2424644972') from None
    return files


def main():
    return run(*prepare_runtime())


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except ValueError as error:
        raise SystemExit(str(error)) from None
