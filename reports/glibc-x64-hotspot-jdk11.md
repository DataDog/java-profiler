---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 23:16:37 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 64 |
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
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 38-64 cores)</summary>

```
1797480715 38
1797480720 38
1797480725 38
1797480730 38
1797480735 38
1797480740 38
1797480745 38
1797480750 38
1797480755 38
1797480760 47
1797480765 47
1797480770 47
1797480775 47
1797480780 47
1797480785 47
1797480790 45
1797480795 45
1797480800 45
1797480805 45
1797480810 45
```
</details>

---

