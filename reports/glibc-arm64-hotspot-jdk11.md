---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 06:06:38 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797850986 32
1797850991 32
1797850996 32
1797851001 32
1797851006 32
1797851011 32
1797851016 32
1797851021 32
1797851026 32
1797851031 32
1797851036 32
1797851041 32
1797851046 32
1797851051 32
1797851056 32
1797851061 32
1797851066 32
1797851071 32
1797851076 32
1797851081 32
```
</details>

---

