---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 12:03:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 81 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (4 unique values: 66-81 cores)</summary>

```
1797267492 81
1797267497 81
1797267502 72
1797267507 72
1797267512 71
1797267517 71
1797267522 71
1797267527 71
1797267532 71
1797267537 71
1797267542 71
1797267547 66
1797267552 66
1797267557 66
1797267562 66
1797267567 66
1797267572 66
1797267577 66
1797267582 66
1797267587 66
```
</details>

---

