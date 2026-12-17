---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:53:32 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 8 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 54-56 cores)</summary>

```
1797482986 54
1797482991 54
1797482996 54
1797483001 54
1797483006 54
1797483011 54
1797483016 54
1797483021 54
1797483026 54
1797483031 54
1797483036 56
1797483041 56
1797483046 56
1797483051 56
1797483056 56
1797483061 56
1797483066 56
1797483071 56
1797483076 56
1797483081 56
```
</details>

---

