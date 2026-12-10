---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 13:43:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 29-59 cores)</summary>

```
1796927923 59
1796927928 39
1796927933 39
1796927938 39
1796927943 39
1796927948 39
1796927953 39
1796927958 39
1796927963 39
1796927968 34
1796927973 34
1796927978 29
1796927983 29
1796927988 29
1796927993 29
1796927998 29
1796928003 29
1796928008 29
1796928013 29
1796928018 29
```
</details>

---

