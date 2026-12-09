---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-09 07:17:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 275 |
| Sample Rate | 4.58/sec |
| Health Score | 286% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 315 |
| Sample Rate | 5.25/sec |
| Health Score | 328% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 79-83 cores)</summary>

```
1796818380 83
1796818385 83
1796818390 83
1796818395 83
1796818400 83
1796818405 83
1796818410 83
1796818415 83
1796818420 83
1796818425 83
1796818430 81
1796818435 81
1796818440 81
1796818445 81
1796818450 81
1796818455 81
1796818460 81
1796818465 79
1796818470 79
1796818475 79
```
</details>

---

