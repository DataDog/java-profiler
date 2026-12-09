---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:15:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1385 |
| Sample Rate | 23.08/sec |
| Health Score | 1442% |
| Threads | 13 |
| Allocations | 765 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1421 |
| Sample Rate | 23.68/sec |
| Health Score | 1480% |
| Threads | 19 |
| Allocations | 906 |

<details>
<summary>CPU Timeline (2 unique values: 26-28 cores)</summary>

```
1796825405 28
1796825410 28
1796825415 28
1796825420 28
1796825425 28
1796825430 28
1796825435 28
1796825440 28
1796825445 28
1796825450 26
1796825455 26
1796825460 26
1796825465 26
1796825470 26
1796825475 26
1796825480 26
1796825485 26
1796825490 26
1796825495 26
1796825500 26
```
</details>

---

