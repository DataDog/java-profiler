---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:43:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 12 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 8 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796927921 64
1796927926 64
1796927931 64
1796927936 64
1796927941 64
1796927946 64
1796927951 64
1796927956 64
1796927961 64
1796927966 64
1796927971 64
1796927976 64
1796927981 64
1796927986 64
1796927991 64
1796927996 64
1796928001 64
1796928006 64
1796928011 64
1796928016 64
```
</details>

---

