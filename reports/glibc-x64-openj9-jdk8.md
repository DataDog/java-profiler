---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-16 23:05:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 5 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 5 |
| Sample Rate | 0.08/sec |
| Health Score | 5% |
| Threads | 4 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 47-65 cores)</summary>

```
1797480105 47
1797480110 49
1797480115 49
1797480120 49
1797480125 51
1797480130 51
1797480135 51
1797480140 51
1797480145 51
1797480150 51
1797480155 51
1797480160 51
1797480165 61
1797480170 61
1797480175 61
1797480180 61
1797480185 58
1797480190 58
1797480195 58
1797480200 65
```
</details>

---

