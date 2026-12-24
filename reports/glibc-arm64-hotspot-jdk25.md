---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-24 05:54:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1798109416 30
1798109421 30
1798109426 30
1798109431 30
1798109436 30
1798109441 30
1798109446 30
1798109451 30
1798109456 30
1798109461 30
1798109466 30
1798109471 30
1798109476 30
1798109481 30
1798109486 30
1798109491 30
1798109496 30
1798109501 30
1798109506 30
1798109511 30
```
</details>

---

