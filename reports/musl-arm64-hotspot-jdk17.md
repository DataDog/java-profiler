---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:41:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 8 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 9 |
| Allocations | 30 |

<details>
<summary>CPU Timeline (3 unique values: 34-39 cores)</summary>

```
1796834287 37
1796834292 34
1796834297 34
1796834302 39
1796834307 39
1796834312 39
1796834317 39
1796834322 39
1796834327 39
1796834332 39
1796834337 39
1796834342 39
1796834347 39
1796834352 39
1796834357 39
1796834362 39
1796834367 39
1796834372 39
1796834377 39
1796834382 39
```
</details>

---

