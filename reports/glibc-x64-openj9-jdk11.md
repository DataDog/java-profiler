---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:00:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 11 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (6 unique values: 29-57 cores)</summary>

```
1796925410 46
1796925415 46
1796925420 46
1796925425 48
1796925430 48
1796925435 46
1796925440 46
1796925445 46
1796925450 46
1796925455 55
1796925460 55
1796925465 55
1796925470 57
1796925475 57
1796925480 57
1796925485 57
1796925490 29
1796925495 29
1796925500 31
1796925505 31
```
</details>

---

