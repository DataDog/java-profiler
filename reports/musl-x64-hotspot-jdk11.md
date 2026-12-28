---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-27 20:32:15 EST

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
| CPU Cores (start) | 13 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 8 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 11-13 cores)</summary>

```
1798421277 13
1798421282 13
1798421287 13
1798421292 13
1798421297 13
1798421302 13
1798421307 13
1798421312 13
1798421317 13
1798421322 13
1798421327 13
1798421332 13
1798421337 13
1798421342 13
1798421347 11
1798421352 11
1798421357 11
1798421362 11
1798421367 11
1798421372 11
```
</details>

---

