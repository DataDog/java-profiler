---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 23:53:32 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 68-77 cores)</summary>

```
1797482981 68
1797482986 68
1797482991 68
1797482996 77
1797483001 77
1797483006 77
1797483011 77
1797483016 77
1797483021 77
1797483026 77
1797483031 77
1797483036 77
1797483041 77
1797483046 77
1797483051 77
1797483056 77
1797483061 77
1797483066 77
1797483071 77
1797483076 77
```
</details>

---

