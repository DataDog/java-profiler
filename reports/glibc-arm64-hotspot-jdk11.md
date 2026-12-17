---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 23:05:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 39-64 cores)</summary>

```
1797480105 39
1797480110 39
1797480115 44
1797480120 44
1797480125 44
1797480130 44
1797480135 44
1797480140 44
1797480145 44
1797480150 44
1797480155 64
1797480160 64
1797480165 64
1797480170 64
1797480175 64
1797480180 64
1797480185 64
1797480190 64
1797480195 44
1797480200 44
```
</details>

---

