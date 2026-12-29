---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-29 08:10:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 11 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 11 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (6 unique values: 45-59 cores)</summary>

```
1798549595 49
1798549600 51
1798549605 51
1798549610 51
1798549615 51
1798549620 53
1798549625 53
1798549630 53
1798549635 53
1798549640 53
1798549645 53
1798549650 53
1798549655 53
1798549660 59
1798549665 59
1798549670 54
1798549675 54
1798549680 54
1798549685 54
1798549690 54
```
</details>

---

