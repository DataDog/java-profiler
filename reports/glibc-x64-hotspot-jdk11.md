---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 10:43:43 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 149 |
| Sample Rate | 2.48/sec |
| Health Score | 155% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 38-42 cores)</summary>

```
1797003536 40
1797003541 40
1797003546 40
1797003551 40
1797003556 40
1797003561 38
1797003566 38
1797003571 38
1797003576 38
1797003581 38
1797003586 38
1797003591 38
1797003596 38
1797003601 38
1797003606 38
1797003611 38
1797003616 38
1797003621 38
1797003626 38
1797003631 38
```
</details>

---

