---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 21:48:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 11 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 47-96 cores)</summary>

```
1797561907 49
1797561912 49
1797561917 49
1797561922 47
1797561927 47
1797561932 75
1797561937 75
1797561942 75
1797561947 75
1797561952 94
1797561957 94
1797561962 94
1797561967 94
1797561972 94
1797561977 94
1797561982 94
1797561987 94
1797561992 94
1797561997 94
1797562002 96
```
</details>

---

