---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:27:04 EST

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
| CPU Cores (start) | 58 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 484 |
| Sample Rate | 8.07/sec |
| Health Score | 504% |
| Threads | 9 |
| Allocations | 386 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 551 |
| Sample Rate | 9.18/sec |
| Health Score | 574% |
| Threads | 10 |
| Allocations | 561 |

<details>
<summary>CPU Timeline (2 unique values: 56-58 cores)</summary>

```
1796642575 58
1796642580 58
1796642585 58
1796642590 58
1796642595 58
1796642600 58
1796642605 56
1796642610 56
1796642615 56
1796642620 56
1796642625 58
1796642630 58
1796642635 58
1796642640 58
1796642645 56
1796642650 56
1796642655 56
1796642660 56
1796642665 56
1796642670 56
```
</details>

---

