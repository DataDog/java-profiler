---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 12:03:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 90 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 68-84 cores)</summary>

```
1797267492 84
1797267497 76
1797267502 76
1797267507 68
1797267512 68
1797267517 68
1797267522 68
1797267527 68
1797267532 68
1797267537 68
1797267542 68
1797267547 68
1797267552 68
1797267557 68
1797267562 68
1797267567 68
1797267572 68
1797267577 68
1797267582 68
1797267587 68
```
</details>

---

