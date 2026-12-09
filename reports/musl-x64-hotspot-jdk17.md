---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:49:23 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 56-77 cores)</summary>

```
1796834635 56
1796834640 56
1796834646 56
1796834651 56
1796834656 56
1796834661 56
1796834666 56
1796834671 56
1796834676 56
1796834681 56
1796834686 56
1796834691 65
1796834696 65
1796834701 68
1796834706 68
1796834711 68
1796834716 77
1796834721 77
1796834726 77
1796834731 77
```
</details>

---

