---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 13:31:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 55-58 cores)</summary>

```
1797877474 55
1797877479 55
1797877484 55
1797877489 58
1797877494 58
1797877499 56
1797877504 56
1797877509 56
1797877514 56
1797877519 56
1797877524 56
1797877529 56
1797877534 56
1797877539 56
1797877544 56
1797877549 56
1797877554 56
1797877559 56
1797877564 56
1797877569 56
```
</details>

---

