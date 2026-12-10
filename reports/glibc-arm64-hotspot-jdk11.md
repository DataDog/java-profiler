---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:43:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 49-59 cores)</summary>

```
1796927926 59
1796927931 59
1796927936 59
1796927941 59
1796927946 59
1796927951 59
1796927956 59
1796927961 59
1796927966 59
1796927971 59
1796927976 59
1796927981 59
1796927986 54
1796927991 54
1796927996 54
1796928001 54
1796928006 54
1796928011 54
1796928016 54
1796928021 54
```
</details>

---

