---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 05:42:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 52-56 cores)</summary>

```
1797935875 52
1797935880 52
1797935885 54
1797935890 54
1797935895 54
1797935900 54
1797935905 54
1797935910 54
1797935915 54
1797935920 54
1797935925 54
1797935930 54
1797935935 56
1797935940 56
1797935945 53
1797935950 53
1797935955 53
1797935960 53
1797935965 53
1797935970 53
```
</details>

---

