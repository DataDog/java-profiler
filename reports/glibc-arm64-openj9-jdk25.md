---
layout: default
title: glibc-arm64-openj9-jdk25
---

## glibc-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 06:37:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1368 |
| Sample Rate | 22.80/sec |
| Health Score | 1425% |
| Threads | 13 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1456 |
| Sample Rate | 24.27/sec |
| Health Score | 1517% |
| Threads | 18 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 42-64 cores)</summary>

```
1796815932 62
1796815937 64
1796815942 64
1796815947 44
1796815952 44
1796815957 44
1796815962 44
1796815967 44
1796815972 44
1796815977 44
1796815982 44
1796815987 42
1796815992 42
1796815997 42
1796816002 42
1796816007 42
1796816012 42
1796816017 42
1796816022 42
1796816027 42
```
</details>

---

