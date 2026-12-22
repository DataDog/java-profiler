---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 07:47:34 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (6 unique values: 67-85 cores)</summary>

```
1797943420 83
1797943425 83
1797943430 83
1797943435 83
1797943440 73
1797943445 73
1797943450 73
1797943455 73
1797943460 75
1797943465 75
1797943470 85
1797943475 85
1797943480 85
1797943485 76
1797943490 76
1797943495 76
1797943500 76
1797943505 76
1797943510 76
1797943515 76
```
</details>

---

