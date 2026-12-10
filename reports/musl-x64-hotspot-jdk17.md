---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 09:50:04 EST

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
| CPU Cores (start) | 89 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 70-91 cores)</summary>

```
1796913916 89
1796913921 89
1796913926 89
1796913932 89
1796913937 87
1796913942 87
1796913947 89
1796913952 89
1796913957 89
1796913962 91
1796913967 91
1796913972 89
1796913977 89
1796913982 89
1796913987 89
1796913992 89
1796913997 89
1796914002 87
1796914007 87
1796914012 87
```
</details>

---

