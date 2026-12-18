---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 09:36:44 EST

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
| CPU Cores (start) | 70 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 12 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 70-78 cores)</summary>

```
1797604376 70
1797604381 70
1797604386 70
1797604391 70
1797604396 73
1797604401 73
1797604406 73
1797604412 73
1797604417 73
1797604422 73
1797604427 73
1797604432 73
1797604437 73
1797604442 73
1797604447 73
1797604452 73
1797604457 76
1797604462 76
1797604467 76
1797604472 76
```
</details>

---

