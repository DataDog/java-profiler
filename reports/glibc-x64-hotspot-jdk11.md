---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:31:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 24-27 cores)</summary>

```
1796916352 25
1796916357 27
1796916362 27
1796916367 27
1796916372 27
1796916377 27
1796916382 27
1796916387 27
1796916392 27
1796916397 24
1796916402 24
1796916407 24
1796916412 24
1796916417 24
1796916422 24
1796916427 24
1796916432 24
1796916437 24
1796916442 24
1796916447 24
```
</details>

---

