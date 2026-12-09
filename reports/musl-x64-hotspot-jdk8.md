---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 09:15:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1038 |
| Sample Rate | 17.30/sec |
| Health Score | 1081% |
| Threads | 12 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1205 |
| Sample Rate | 20.08/sec |
| Health Score | 1255% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (6 unique values: 66-73 cores)</summary>

```
1796825425 69
1796825430 69
1796825435 69
1796825440 69
1796825445 69
1796825450 69
1796825455 69
1796825460 72
1796825465 72
1796825470 68
1796825475 68
1796825480 68
1796825485 68
1796825490 68
1796825495 68
1796825500 68
1796825505 66
1796825510 66
1796825515 71
1796825520 71
```
</details>

---

