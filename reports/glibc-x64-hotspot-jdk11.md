---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 11:00:34 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 46-57 cores)</summary>

```
1797954930 46
1797954935 46
1797954940 46
1797954945 46
1797954950 49
1797954955 49
1797954960 47
1797954965 47
1797954970 47
1797954975 47
1797954980 56
1797954985 56
1797954990 47
1797954995 47
1797955000 47
1797955005 47
1797955010 47
1797955015 47
1797955020 47
1797955025 47
```
</details>

---

