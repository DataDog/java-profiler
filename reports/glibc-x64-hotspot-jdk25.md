---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 12:08:34 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (5 unique values: 67-82 cores)</summary>

```
1797526962 76
1797526967 76
1797526972 76
1797526977 76
1797526982 76
1797526987 76
1797526992 76
1797526997 76
1797527002 67
1797527007 67
1797527012 67
1797527017 67
1797527022 67
1797527027 67
1797527032 67
1797527037 67
1797527042 76
1797527047 76
1797527052 76
1797527057 73
```
</details>

---

