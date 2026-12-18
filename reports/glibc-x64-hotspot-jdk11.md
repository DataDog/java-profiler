---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 11:22:53 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 6 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (4 unique values: 75-96 cores)</summary>

```
1797610640 75
1797610645 75
1797610650 75
1797610655 75
1797610660 75
1797610665 75
1797610670 77
1797610675 77
1797610680 77
1797610685 77
1797610690 77
1797610695 77
1797610700 77
1797610705 77
1797610710 77
1797610715 77
1797610720 77
1797610725 77
1797610730 96
1797610735 96
```
</details>

---

