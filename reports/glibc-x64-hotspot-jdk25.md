---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 00:03:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 9 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 59-63 cores)</summary>

```
1797310790 61
1797310795 61
1797310800 61
1797310805 61
1797310810 61
1797310815 61
1797310820 61
1797310825 61
1797310830 61
1797310835 61
1797310840 61
1797310845 63
1797310850 63
1797310855 63
1797310860 63
1797310865 63
1797310870 63
1797310875 63
1797310880 63
1797310885 63
```
</details>

---

