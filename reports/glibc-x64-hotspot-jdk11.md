---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 10:45:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 13 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 7 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 39-54 cores)</summary>

```
1797349310 42
1797349315 42
1797349320 42
1797349325 51
1797349330 51
1797349335 51
1797349340 51
1797349345 51
1797349350 51
1797349355 51
1797349360 49
1797349365 49
1797349370 49
1797349375 49
1797349380 49
1797349385 49
1797349390 54
1797349395 54
1797349400 54
1797349405 54
```
</details>

---

