# Copyright 2026, Datadog, Inc.

"""Run load/idle cycles without changing the original chaos classes or launcher."""

import os
from pathlib import Path
import re
import subprocess
import zipfile

from zing_jvm_evidence import marker
from zing_workload_8g import HARNESS, JAR, LIMIT, prepare_runtime, run


SOURCE = Path(__file__).resolve().parent / 'zing-pulses'
BUILD = Path('build/zing-pulses').resolve()
ORIGINAL_MAIN = b'Main-Class: com.datadoghq.profiler.chaos.Main'
DRIVER_MAIN = ORIGINAL_MAIN.removesuffix(b'Main') + b'PulseMain'
DRIVER_CLASS = 'com/datadoghq/profiler/chaos/PulseMain.class'
MANIFEST = 'META-INF/MANIFEST.MF'
PULSE_COMMAND = (*HARNESS[:2], '330', *HARNESS[3:])


def overlay_driver(jar, new_jar, compiled):
    """Copy verified workload entries byte-for-byte and replace only the entry point."""
    with zipfile.ZipFile(jar) as original:
        names = original.namelist()
        if DRIVER_CLASS in names or any(re.fullmatch(r'META-INF/[^/]+\.(?:SF|RSA|DSA|EC)', name, re.I) for name in names):
            raise ValueError('Cannot overlay an existing pulse driver or signed JAR')
        manifest = original.read(MANIFEST)
        if manifest.splitlines().count(ORIGINAL_MAIN) != 1:
            raise ValueError('Unexpected chaos entry point')
        with zipfile.ZipFile(new_jar, 'w', zipfile.ZIP_DEFLATED) as output:
            for record in original.infolist():
                data = original.read(record)
                if record.filename == MANIFEST:
                    data = data.replace(ORIGINAL_MAIN, DRIVER_MAIN, 1)
                output.writestr(record, data)
            output.write(compiled / DRIVER_CLASS, DRIVER_CLASS)


def prepare_driver():
    """Install the pinned workload JDK and build only the diagnostic Java/JNI helpers."""
    dest = os.environ.get('CHAOS_JDK_DIR') or '/opt/jdk-21-zing'
    jdk = Path(subprocess.check_output(['./utils/install-zing.sh', '--version=21', f'--dest={dest}'],
                                      text=True, timeout=240).strip()).resolve()
    classes = BUILD / 'classes'
    classes.mkdir(parents=True, exist_ok=True)
    subprocess.run([jdk / 'bin/javac', '-J-Xms32m', '-J-Xmx256m', '--release', '8', '-cp', JAR,
                    '-d', classes, SOURCE / 'PulseMain.java'], check=True, timeout=45)
    subprocess.run(['cc', '-Wall', '-Wextra', '-Werror', '-O2', '-fPIC', '-shared',
                    '-I', jdk / 'include', '-I', jdk / 'include/linux', '-o', BUILD / 'libchaos_allocator.so',
                    SOURCE / 'allocator.c', '-ldl'], check=True, timeout=20)
    new_jar = JAR.with_name('chaos.pulses.jar')
    overlay_driver(JAR, new_jar, classes)
    new_jar.replace(JAR)
    print('Prepared diagnostic entry point using the verified chaos classes.', flush=True)


def complete_pulses(log):
    """Require every scheduled phase, 13 workers per pulse, and measured idle windows."""
    markers = [item for line in log.splitlines() if (item := marker(line))]
    rows = [m for m in markers if m['event'] == 'pulse_sample']
    expected = [(0, 'warmup'), (0, 'baseline')]
    phases = ('active_start', 'active_end', 'idle_start', 'idle_mid', 'idle_end')
    for cycle in range(1, 4):
        expected.extend((cycle, phase) for phase in phases)
    expected.append((3, 'complete'))
    if [(row['cycle'], row['phase']) for row in rows] != expected:
        return False
    if not all(row['started'] == (13 if row['phase'] in phases[:2] else 0) for row in rows):
        return False
    if rows[1]['elapsed_ms'] - rows[0]['elapsed_ms'] < 30_000:
        return False
    for cycle in range(3):
        active_start, active_end, idle_start, idle_mid, idle_end = rows[2 + 5 * cycle:7 + 5 * cycle]
        if (active_end['elapsed_ms'] - active_start['elapsed_ms'] < 15_000
                or idle_end['elapsed_ms'] - idle_start['elapsed_ms'] < 60_000
                or not active_end['elapsed_ms'] <= idle_start['elapsed_ms'] < idle_mid['elapsed_ms'] < idle_end['elapsed_ms']):
            return False
    return any(m['event'] == 'harness_exit' and m['rc'] == 0 and m['requested_s'] == 330 for m in markers)


def main():
    files = prepare_runtime()
    if files[0].read_text().strip() != str(LIMIT):
        raise ValueError('Runner did not admit exactly 8 GiB; no diagnostic driver built')
    prepare_driver()
    return run(*files, command=PULSE_COMMAND, verify=complete_pulses, workload='three-pulse workload')


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except ValueError as error:
        raise SystemExit(str(error)) from None
