---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-02 16:13:13 EST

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
| CPU Cores (start) | 62 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 62-87 cores)</summary>

```
1796245617 62
1796245622 62
1796245627 62
1796245632 62
1796245637 62
1796245642 62
1796245647 62
1796245652 62
1796245657 62
1796245662 62
1796245667 62
1796245672 62
1796245677 62
1796245682 62
1796245688 62
1796245693 62
1796245698 69
1796245703 69
1796245708 69
1796245713 87
```
</details>

---

