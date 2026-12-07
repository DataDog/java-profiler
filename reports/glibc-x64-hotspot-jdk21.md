---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 11:25:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 11 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 66-73 cores)</summary>

```
1796660474 68
1796660479 66
1796660484 66
1796660489 66
1796660494 66
1796660499 66
1796660504 66
1796660510 66
1796660515 66
1796660520 71
1796660525 71
1796660530 71
1796660535 73
1796660540 73
1796660545 73
1796660550 73
1796660555 73
1796660560 73
1796660565 73
1796660570 73
```
</details>

---

