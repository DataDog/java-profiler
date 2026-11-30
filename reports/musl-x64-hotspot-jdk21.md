---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-11-30 09:17:43 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (2 unique values: 55-57 cores)</summary>

```
1796047958 57
1796047963 57
1796047968 57
1796047973 57
1796047978 57
1796047983 57
1796047988 57
1796047993 57
1796047998 57
1796048004 57
1796048009 57
1796048014 57
1796048019 57
1796048024 57
1796048029 55
1796048034 55
1796048039 55
1796048044 55
1796048049 55
1796048054 55
```
</details>

---

