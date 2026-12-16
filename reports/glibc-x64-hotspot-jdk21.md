---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 09:21:06 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 11 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 80-87 cores)</summary>

```
1797430641 82
1797430646 82
1797430651 82
1797430656 82
1797430661 82
1797430666 82
1797430671 82
1797430676 80
1797430681 80
1797430686 80
1797430691 80
1797430696 80
1797430701 80
1797430706 80
1797430711 85
1797430716 85
1797430721 85
1797430726 85
1797430731 87
1797430736 87
```
</details>

---

