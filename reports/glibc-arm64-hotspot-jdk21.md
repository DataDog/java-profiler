---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 12:58:22 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1796925289 46
1796925294 46
1796925299 46
1796925304 46
1796925309 46
1796925314 46
1796925319 46
1796925324 46
1796925329 46
1796925334 46
1796925339 46
1796925344 46
1796925349 46
1796925354 46
1796925359 64
1796925364 64
1796925369 64
1796925374 64
1796925379 64
1796925384 64
```
</details>

---

