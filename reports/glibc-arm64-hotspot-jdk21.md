---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 11:30:57 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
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
| CPU Samples | 1401 |
| Sample Rate | 23.35/sec |
| Health Score | 1459% |
| Threads | 14 |
| Allocations | 808 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1534 |
| Sample Rate | 25.57/sec |
| Health Score | 1598% |
| Threads | 19 |
| Allocations | 880 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796747203 64
1796747208 64
1796747213 64
1796747218 64
1796747223 64
1796747228 64
1796747233 64
1796747238 64
1796747243 64
1796747248 64
1796747253 64
1796747259 64
1796747264 64
1796747269 64
1796747274 64
1796747279 64
1796747284 64
1796747289 64
1796747294 64
1796747299 64
```
</details>

---

