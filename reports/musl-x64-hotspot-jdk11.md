---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 23:53:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 13 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 48-77 cores)</summary>

```
1797482971 60
1797482976 60
1797482981 77
1797482986 77
1797482991 55
1797482996 55
1797483001 55
1797483006 55
1797483011 55
1797483016 55
1797483021 74
1797483026 74
1797483031 74
1797483036 74
1797483041 74
1797483046 74
1797483051 74
1797483056 48
1797483061 48
1797483066 48
```
</details>

---

