---
layout: default
title: glibc-arm64-openj9-jdk25
---

## glibc-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1490 |
| Sample Rate | 24.83/sec |
| Health Score | 1552% |
| Threads | 15 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1628 |
| Sample Rate | 27.13/sec |
| Health Score | 1696% |
| Threads | 18 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (2 unique values: 34-64 cores)</summary>

```
1796825477 64
1796825482 64
1796825487 64
1796825492 64
1796825497 64
1796825502 34
1796825507 34
1796825512 34
1796825517 34
1796825522 34
1796825527 34
1796825532 34
1796825537 34
1796825543 34
1796825548 34
1796825553 34
1796825558 34
1796825563 34
1796825568 34
1796825573 34
```
</details>

---

