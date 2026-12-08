---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 10:30:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 880 |
| Sample Rate | 14.67/sec |
| Health Score | 917% |
| Threads | 12 |
| Allocations | 833 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1215 |
| Sample Rate | 20.25/sec |
| Health Score | 1266% |
| Threads | 18 |
| Allocations | 767 |

<details>
<summary>CPU Timeline (2 unique values: 28-30 cores)</summary>

```
1796743557 28
1796743562 28
1796743567 28
1796743572 28
1796743577 28
1796743582 28
1796743587 28
1796743592 28
1796743597 28
1796743602 28
1796743607 28
1796743612 28
1796743617 28
1796743622 28
1796743627 28
1796743632 30
1796743637 30
1796743642 30
1796743647 30
1796743652 30
```
</details>

---

