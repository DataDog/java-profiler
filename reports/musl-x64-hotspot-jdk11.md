---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:43:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 90 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 161 |
| Sample Rate | 2.68/sec |
| Health Score | 168% |
| Threads | 12 |
| Allocations | 33 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 90-96 cores)</summary>

```
1796927915 90
1796927920 90
1796927926 90
1796927931 90
1796927936 90
1796927941 90
1796927946 92
1796927951 92
1796927956 94
1796927961 94
1796927966 94
1796927971 94
1796927976 94
1796927981 96
1796927986 96
1796927991 96
1796927996 96
1796928001 96
1796928006 96
1796928011 96
```
</details>

---

