---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-07 12:13:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 72-85 cores)</summary>

```
1796663208 85
1796663213 85
1796663218 85
1796663223 85
1796663228 85
1796663233 85
1796663238 85
1796663243 85
1796663248 85
1796663253 85
1796663258 72
1796663263 72
1796663268 72
1796663273 72
1796663278 72
1796663283 72
1796663288 72
1796663293 78
1796663298 78
1796663303 78
```
</details>

---

