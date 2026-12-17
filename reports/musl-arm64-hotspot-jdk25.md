---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 07:14:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 49 |
| Sample Rate | 0.82/sec |
| Health Score | 51% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 8 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 45-64 cores)</summary>

```
1797509435 50
1797509440 50
1797509445 50
1797509450 45
1797509455 45
1797509460 45
1797509465 45
1797509470 45
1797509475 45
1797509480 45
1797509485 45
1797509490 45
1797509495 45
1797509500 50
1797509506 50
1797509511 50
1797509516 52
1797509521 52
1797509526 52
1797509531 52
```
</details>

---

