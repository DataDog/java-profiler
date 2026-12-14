---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:01:24 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 7 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 42-52 cores)</summary>

```
1797267346 42
1797267351 42
1797267356 42
1797267361 42
1797267366 42
1797267371 42
1797267376 42
1797267381 42
1797267386 42
1797267391 42
1797267397 42
1797267402 42
1797267407 42
1797267412 42
1797267417 42
1797267422 42
1797267427 47
1797267432 47
1797267437 47
1797267442 47
```
</details>

---

