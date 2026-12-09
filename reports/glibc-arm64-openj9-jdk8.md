---
layout: default
title: glibc-arm64-openj9-jdk8
---

## glibc-arm64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 189 |
| Sample Rate | 3.15/sec |
| Health Score | 197% |
| Threads | 13 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 183 |
| Sample Rate | 3.05/sec |
| Health Score | 191% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 42-64 cores)</summary>

```
1796825422 42
1796825427 42
1796825432 42
1796825437 42
1796825442 42
1796825447 42
1796825452 42
1796825457 64
1796825462 64
1796825467 64
1796825472 64
1796825477 64
1796825482 64
1796825487 64
1796825492 64
1796825497 44
1796825502 44
1796825507 44
1796825512 44
1796825517 44
```
</details>

---

