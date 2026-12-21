---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:35:23 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 27 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 27-64 cores)</summary>

```
1797877895 47
1797877900 47
1797877905 47
1797877910 47
1797877915 47
1797877920 47
1797877925 47
1797877930 47
1797877935 47
1797877940 47
1797877945 47
1797877950 64
1797877955 64
1797877960 64
1797877965 64
1797877970 64
1797877975 64
1797877980 64
1797877985 64
1797877990 64
```
</details>

---

