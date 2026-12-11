---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 04:35:43 EST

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
| CPU Cores (start) | 87 |
| CPU Cores (end) | 93 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 87-93 cores)</summary>

```
1796981422 87
1796981427 87
1796981432 87
1796981437 89
1796981442 89
1796981447 89
1796981452 89
1796981457 89
1796981462 89
1796981467 89
1796981472 89
1796981477 91
1796981482 91
1796981487 91
1796981492 91
1796981497 93
1796981502 93
1796981507 93
1796981512 93
1796981517 93
```
</details>

---

