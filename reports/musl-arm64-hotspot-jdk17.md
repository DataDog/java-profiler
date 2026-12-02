---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-02 16:13:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 27 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 27-56 cores)</summary>

```
1796245625 27
1796245630 56
1796245635 56
1796245640 56
1796245645 56
1796245650 56
1796245655 56
1796245660 56
1796245665 56
1796245670 56
1796245675 56
1796245680 56
1796245685 56
1796245690 56
1796245695 56
1796245700 56
1796245705 56
1796245710 56
1796245715 56
1796245720 56
```
</details>

---

