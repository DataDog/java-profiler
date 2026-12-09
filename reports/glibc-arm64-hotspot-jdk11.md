---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:19:37 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 7 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796832943 47
1796832948 42
1796832953 42
1796832958 42
1796832963 42
1796832968 42
1796832973 42
1796832978 42
1796832983 42
1796832988 42
1796832993 42
1796832998 42
1796833003 42
1796833008 42
1796833013 42
1796833018 42
1796833023 42
1796833028 42
1796833033 42
1796833038 47
```
</details>

---

