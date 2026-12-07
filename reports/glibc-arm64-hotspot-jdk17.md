---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-07 09:04:15 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796651912 47
1796651917 47
1796651922 47
1796651927 47
1796651932 47
1796651937 47
1796651942 47
1796651947 47
1796651952 42
1796651957 42
1796651962 42
1796651967 42
1796651972 42
1796651977 42
1796651982 42
1796651987 42
1796651992 42
1796651997 42
1796652002 42
1796652007 42
```
</details>

---

