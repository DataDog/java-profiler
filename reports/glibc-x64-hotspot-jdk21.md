---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 10:27:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 53-82 cores)</summary>

```
1797520915 53
1797520920 53
1797520925 53
1797520930 53
1797520935 53
1797520940 53
1797520945 53
1797520950 53
1797520955 53
1797520960 53
1797520965 53
1797520971 53
1797520976 73
1797520981 73
1797520986 73
1797520991 73
1797520996 73
1797521001 75
1797521006 75
1797521011 75
```
</details>

---

