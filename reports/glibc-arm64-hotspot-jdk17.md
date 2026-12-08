---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 03:22:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 22 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 12 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 22-30 cores)</summary>

```
1796717886 30
1796717891 30
1796717896 30
1796717901 30
1796717906 30
1796717911 30
1796717916 30
1796717921 30
1796717926 22
1796717931 22
1796717936 22
1796717941 22
1796717946 22
1796717951 22
1796717956 22
1796717961 22
1796717966 22
1796717971 22
1796717976 22
1796717981 22
```
</details>

---

