---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 29 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1312 |
| Sample Rate | 21.87/sec |
| Health Score | 1367% |
| Threads | 15 |
| Allocations | 834 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1552 |
| Sample Rate | 25.87/sec |
| Health Score | 1617% |
| Threads | 18 |
| Allocations | 952 |

<details>
<summary>CPU Timeline (3 unique values: 29-34 cores)</summary>

```
1796815899 29
1796815904 29
1796815909 29
1796815914 29
1796815919 34
1796815924 34
1796815929 30
1796815934 30
1796815939 30
1796815944 30
1796815949 30
1796815954 30
1796815959 30
1796815964 30
1796815969 30
1796815974 30
1796815979 30
1796815984 30
1796815989 30
1796815994 30
```
</details>

---

