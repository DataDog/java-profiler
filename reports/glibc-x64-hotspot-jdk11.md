---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 10:27:32 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 53-75 cores)</summary>

```
1797520889 65
1797520894 65
1797520899 65
1797520904 53
1797520909 53
1797520914 53
1797520919 53
1797520924 53
1797520929 53
1797520934 53
1797520939 53
1797520944 53
1797520949 53
1797520954 53
1797520959 53
1797520964 53
1797520969 53
1797520974 53
1797520979 73
1797520984 73
```
</details>

---

