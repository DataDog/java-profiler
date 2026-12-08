---
layout: default
title: glibc-arm64-openj9-jdk17
---

## glibc-arm64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-08 03:22:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 12 |
| CPU Cores (end) | 19 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 6 |
| Sample Rate | 0.10/sec |
| Health Score | 6% |
| Threads | 5 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (6 unique values: 10-19 cores)</summary>

```
1796717885 12
1796717890 12
1796717895 12
1796717900 10
1796717905 10
1796717910 10
1796717915 13
1796717920 13
1796717925 13
1796717930 13
1796717935 13
1796717940 13
1796717945 10
1796717950 10
1796717955 10
1796717960 10
1796717965 13
1796717970 13
1796717975 15
1796717980 15
```
</details>

---

