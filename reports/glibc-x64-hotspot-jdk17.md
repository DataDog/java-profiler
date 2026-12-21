---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 12:15:38 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 80-87 cores)</summary>

```
1797873019 85
1797873024 85
1797873029 85
1797873034 85
1797873039 87
1797873044 87
1797873049 87
1797873054 87
1797873059 87
1797873064 82
1797873069 82
1797873074 82
1797873079 82
1797873084 80
1797873089 80
1797873094 80
1797873099 80
1797873104 80
1797873109 80
1797873114 80
```
</details>

---

