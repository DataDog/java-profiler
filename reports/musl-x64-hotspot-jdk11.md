---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 07:39:45 EST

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
| CPU Cores (start) | 36 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 151 |
| Sample Rate | 2.52/sec |
| Health Score | 158% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 36-58 cores)</summary>

```
1796906036 36
1796906041 36
1796906046 36
1796906051 36
1796906056 36
1796906061 36
1796906066 36
1796906071 36
1796906076 36
1796906081 36
1796906086 36
1796906091 58
1796906096 58
1796906101 58
1796906106 58
1796906111 58
1796906116 58
1796906121 58
1796906126 56
1796906131 56
```
</details>

---

