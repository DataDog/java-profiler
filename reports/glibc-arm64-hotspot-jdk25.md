---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-03 10:33:57 EST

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
| CPU Cores (start) | 35 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 30-35 cores)</summary>

```
1796311651 35
1796311656 30
1796311661 30
1796311666 30
1796311671 30
1796311676 30
1796311681 30
1796311686 30
1796311691 30
1796311696 30
1796311701 30
1796311706 30
1796311711 30
1796311716 30
1796311721 30
1796311726 30
1796311731 35
1796311736 35
1796311741 35
1796311746 35
```
</details>

---

