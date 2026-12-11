---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:29:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 12 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 37-90 cores)</summary>

```
1796984696 37
1796984701 37
1796984706 37
1796984711 37
1796984716 37
1796984721 37
1796984726 37
1796984731 37
1796984736 37
1796984741 37
1796984746 54
1796984751 54
1796984757 54
1796984762 54
1796984767 54
1796984772 54
1796984777 54
1796984782 54
1796984787 54
1796984792 54
```
</details>

---

