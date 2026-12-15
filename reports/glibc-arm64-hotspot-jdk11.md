---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 15:13:35 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 59 |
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
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1797365269 39
1797365274 39
1797365279 39
1797365284 39
1797365289 39
1797365294 39
1797365299 44
1797365304 44
1797365309 44
1797365314 44
1797365320 39
1797365325 39
1797365330 39
1797365335 39
1797365340 39
1797365345 39
1797365350 39
1797365355 39
1797365360 39
1797365365 39
```
</details>

---

