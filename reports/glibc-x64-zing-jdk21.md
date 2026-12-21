---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:31:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (4 unique values: 65-74 cores)</summary>

```
1797877469 65
1797877474 65
1797877479 65
1797877484 65
1797877489 65
1797877494 65
1797877499 65
1797877504 67
1797877509 67
1797877514 72
1797877519 72
1797877524 72
1797877529 72
1797877534 72
1797877539 72
1797877544 72
1797877549 74
1797877554 74
1797877559 74
1797877564 74
```
</details>

---

