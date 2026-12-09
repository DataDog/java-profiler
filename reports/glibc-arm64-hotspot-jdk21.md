---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 11:41:53 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 12 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 29-59 cores)</summary>

```
1796834264 59
1796834269 59
1796834274 59
1796834279 29
1796834284 29
1796834289 34
1796834294 34
1796834299 34
1796834304 34
1796834309 34
1796834314 34
1796834319 34
1796834324 34
1796834329 34
1796834334 34
1796834339 34
1796834344 34
1796834349 34
1796834354 34
1796834359 34
```
</details>

---

