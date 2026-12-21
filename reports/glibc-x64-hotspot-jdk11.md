---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:31:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 10 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (6 unique values: 54-64 cores)</summary>

```
1797877459 62
1797877464 60
1797877469 60
1797877474 60
1797877479 60
1797877484 60
1797877489 60
1797877494 60
1797877499 60
1797877504 60
1797877509 60
1797877514 63
1797877519 63
1797877524 54
1797877529 54
1797877534 54
1797877539 63
1797877544 63
1797877549 63
1797877554 63
```
</details>

---

