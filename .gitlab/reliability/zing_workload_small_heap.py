# Copyright 2026, Datadog, Inc.

"""Test headroom at the standard limit without disabling any profiling modes."""

import os
import re

from zing_workload_8g import complete, prepare_runtime, run
from zing_workload_pulses import prepare_profiler

LIMIT = 6 * 1024**3


def complete_small_heap(log):
    """Reject tolerated Java heap OOMs and verify that the smaller heap was selected."""
    return bool(re.search(r'^chaos_heap_MiB=2048$', log, re.MULTILINE)) and complete(log)


def main():
    if (os.environ.get('CHAOS_DIAG_SMALL_HEAP') != '1'
            or any(os.environ.get(key) == '1' for key in ('CHAOS_DIAG_PROFILER_OFF', 'CHAOS_DIAG_NATIVEMEM_OFF'))):
        raise ValueError('Expected only the heap-size diagnostic override')
    files = prepare_runtime()
    prepare_profiler()
    return run(*files, limit=LIMIT, verify=complete_small_heap)


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except ValueError as error:
        raise SystemExit(str(error)) from None
