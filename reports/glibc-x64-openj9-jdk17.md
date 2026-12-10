---
layout: default
title: glibc-x64-openj9-jdk17
---

## glibc-x64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-10 12:29:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 3 |
| Sample Rate | 0.05/sec |
| Health Score | 3% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 36-39 cores)</summary>

```
1796923523 39
1796923528 39
1796923533 39
1796923538 39
1796923543 39
1796923548 39
1796923553 39
1796923558 36
1796923563 36
1796923568 36
1796923573 36
1796923578 36
1796923583 36
1796923588 36
1796923593 36
1796923598 36
1796923603 36
1796923608 36
1796923613 36
1796923618 36
```
</details>

---

