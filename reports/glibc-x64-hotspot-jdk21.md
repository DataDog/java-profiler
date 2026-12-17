---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 21:24:35 EST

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
| CPU Cores (start) | 73 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 11 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 71-77 cores)</summary>

```
1797473970 73
1797473975 73
1797473980 73
1797473985 73
1797473990 71
1797473995 71
1797474000 71
1797474005 71
1797474010 71
1797474015 71
1797474020 75
1797474025 75
1797474030 75
1797474035 75
1797474040 75
1797474045 75
1797474050 75
1797474055 75
1797474060 77
1797474065 77
```
</details>

---

