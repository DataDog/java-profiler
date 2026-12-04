---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-04 00:04:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 27 |
| CPU Cores (end) | 17 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 244 |
| Sample Rate | 4.07/sec |
| Health Score | 254% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 43 |
| Sample Rate | 0.72/sec |
| Health Score | 45% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 17-27 cores)</summary>

```
1796360473 27
1796360478 27
1796360483 27
1796360488 27
1796360493 27
1796360498 27
1796360503 27
1796360508 27
1796360513 27
1796360518 27
1796360523 27
1796360528 19
1796360533 19
1796360538 19
1796360543 19
1796360548 19
1796360553 19
1796360558 19
1796360563 19
1796360568 19
```
</details>

---

