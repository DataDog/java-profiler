---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 08:27:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 156 |
| Sample Rate | 2.60/sec |
| Health Score | 162% |
| Threads | 11 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 43-49 cores)</summary>

```
1797427357 49
1797427362 49
1797427367 49
1797427372 49
1797427377 49
1797427382 49
1797427387 49
1797427392 49
1797427397 49
1797427402 49
1797427407 49
1797427412 49
1797427418 47
1797427423 47
1797427428 47
1797427433 47
1797427438 47
1797427443 47
1797427448 45
1797427453 45
```
</details>

---

