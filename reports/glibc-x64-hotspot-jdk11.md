---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 03:58:00 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 7 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 82-86 cores)</summary>

```
1797584064 82
1797584069 84
1797584074 84
1797584079 84
1797584084 86
1797584089 86
1797584094 86
1797584099 86
1797584104 86
1797584109 86
1797584114 86
1797584119 86
1797584124 86
1797584129 86
1797584134 86
1797584139 86
1797584144 86
1797584149 86
1797584154 86
1797584159 86
```
</details>

---

