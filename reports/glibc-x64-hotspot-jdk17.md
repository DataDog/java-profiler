---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 11:02:07 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 67-78 cores)</summary>

```
1797436694 67
1797436699 67
1797436704 69
1797436709 69
1797436714 78
1797436719 78
1797436724 78
1797436729 78
1797436734 78
1797436739 78
1797436744 78
1797436749 78
1797436755 78
1797436760 78
1797436765 78
1797436770 78
1797436775 78
1797436780 78
1797436785 78
1797436790 78
```
</details>

---

