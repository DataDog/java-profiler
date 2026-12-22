---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 10:43:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 11 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (2 unique values: 44-48 cores)</summary>

```
1797953967 44
1797953972 44
1797953977 44
1797953982 44
1797953987 44
1797953992 48
1797953997 48
1797954002 48
1797954007 48
1797954012 48
1797954017 48
1797954022 48
1797954027 48
1797954032 48
1797954037 48
1797954042 48
1797954047 48
1797954052 48
1797954058 48
1797954063 48
```
</details>

---

