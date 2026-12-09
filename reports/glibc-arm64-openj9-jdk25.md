---
layout: default
title: glibc-arm64-openj9-jdk25
---

## glibc-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 07:17:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1443 |
| Sample Rate | 24.05/sec |
| Health Score | 1503% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1575 |
| Sample Rate | 26.25/sec |
| Health Score | 1641% |
| Threads | 19 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 47-48 cores)</summary>

```
1796818367 48
1796818372 47
1796818377 47
1796818382 47
1796818387 47
1796818392 47
1796818397 47
1796818402 48
1796818407 48
1796818412 48
1796818417 48
1796818422 48
1796818427 48
1796818432 48
1796818437 48
1796818442 48
1796818447 48
1796818452 48
1796818457 48
1796818462 48
```
</details>

---

