---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 05:39:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 19 |
| CPU Cores (end) | 22 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1021 |
| Sample Rate | 17.02/sec |
| Health Score | 1064% |
| Threads | 13 |
| Allocations | 733 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1168 |
| Sample Rate | 19.47/sec |
| Health Score | 1217% |
| Threads | 16 |
| Allocations | 864 |

<details>
<summary>CPU Timeline (4 unique values: 18-22 cores)</summary>

```
1796812372 19
1796812377 19
1796812382 19
1796812387 19
1796812392 19
1796812397 19
1796812402 19
1796812407 19
1796812412 19
1796812417 19
1796812423 19
1796812428 19
1796812433 19
1796812438 19
1796812443 19
1796812448 19
1796812453 19
1796812458 19
1796812463 19
1796812468 19
```
</details>

---

