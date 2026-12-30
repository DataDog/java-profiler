---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-30 11:11:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 38 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 149 |
| Sample Rate | 2.48/sec |
| Health Score | 155% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 38-64 cores)</summary>

```
1798646851 38
1798646856 38
1798646861 38
1798646866 40
1798646871 40
1798646876 40
1798646881 40
1798646886 40
1798646891 40
1798646896 48
1798646901 48
1798646906 48
1798646911 48
1798646916 48
1798646921 48
1798646926 48
1798646931 48
1798646936 48
1798646941 48
1798646946 64
```
</details>

---

