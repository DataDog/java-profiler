---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 12:15:38 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 56 |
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
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 56-66 cores)</summary>

```
1797873024 57
1797873029 57
1797873034 57
1797873039 57
1797873044 57
1797873049 57
1797873054 57
1797873059 57
1797873064 66
1797873069 66
1797873074 58
1797873079 58
1797873084 58
1797873089 58
1797873094 58
1797873099 58
1797873104 56
1797873109 56
1797873114 56
1797873119 56
```
</details>

---

