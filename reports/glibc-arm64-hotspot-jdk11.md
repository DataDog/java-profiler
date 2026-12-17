---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 23:04:08 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797479939 30
1797479944 30
1797479949 30
1797479954 30
1797479959 30
1797479964 30
1797479969 30
1797479974 30
1797479979 30
1797479984 30
1797479989 30
1797479994 30
1797479999 30
1797480004 30
1797480009 30
1797480014 30
1797480019 30
1797480024 30
1797480029 30
1797480034 30
```
</details>

---

