---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:35:25 EST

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
| CPU Cores (start) | 69 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 8 |
| Allocations | 39 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (6 unique values: 69-78 cores)</summary>

```
1797877932 69
1797877937 69
1797877942 69
1797877947 78
1797877952 78
1797877957 75
1797877962 75
1797877967 75
1797877972 75
1797877977 75
1797877982 75
1797877987 75
1797877992 75
1797877997 75
1797878002 75
1797878007 74
1797878012 74
1797878017 74
1797878022 77
1797878027 77
```
</details>

---

