---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 23:05:57 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (6 unique values: 47-65 cores)</summary>

```
1797480075 47
1797480080 47
1797480085 47
1797480090 47
1797480095 47
1797480100 47
1797480105 47
1797480110 49
1797480115 49
1797480120 51
1797480125 51
1797480130 51
1797480135 51
1797480140 51
1797480145 51
1797480150 51
1797480156 51
1797480161 51
1797480166 61
1797480171 61
```
</details>

---

