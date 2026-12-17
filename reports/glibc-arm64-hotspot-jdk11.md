---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 09:35:27 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 58 |
| Sample Rate | 0.97/sec |
| Health Score | 61% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 40-64 cores)</summary>

```
1797517909 40
1797517914 40
1797517919 44
1797517924 44
1797517929 44
1797517934 62
1797517939 62
1797517944 62
1797517949 62
1797517954 62
1797517959 62
1797517964 62
1797517969 62
1797517974 62
1797517979 62
1797517984 62
1797517989 62
1797517994 62
1797517999 62
1797518004 62
```
</details>

---

