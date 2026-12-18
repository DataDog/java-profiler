---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 16:44:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 11 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 44-54 cores)</summary>

```
1797630076 44
1797630081 44
1797630086 44
1797630091 44
1797630096 44
1797630101 44
1797630106 44
1797630111 44
1797630116 44
1797630121 44
1797630126 44
1797630131 44
1797630136 47
1797630141 47
1797630146 47
1797630151 47
1797630156 47
1797630161 47
1797630166 47
1797630171 54
```
</details>

---

