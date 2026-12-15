---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 21:02:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 38 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 11 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (5 unique values: 35-57 cores)</summary>

```
1797299917 37
1797299922 37
1797299927 37
1797299932 37
1797299937 35
1797299942 35
1797299947 57
1797299952 57
1797299957 57
1797299962 57
1797299967 57
1797299972 57
1797299977 57
1797299982 57
1797299987 57
1797299992 57
1797299997 57
1797300002 57
1797300007 40
1797300012 40
```
</details>

---

