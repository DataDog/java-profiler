---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 14:07:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 71 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (6 unique values: 66-89 cores)</summary>

```
1796929375 71
1796929380 71
1796929385 71
1796929390 71
1796929395 69
1796929400 69
1796929405 69
1796929410 66
1796929415 66
1796929420 66
1796929425 66
1796929430 68
1796929435 68
1796929440 68
1796929445 68
1796929450 68
1796929455 68
1796929460 89
1796929465 89
1796929470 89
```
</details>

---

