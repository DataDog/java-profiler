---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 05:38:05 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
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
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 12 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797589949 32
1797589954 32
1797589959 32
1797589964 32
1797589969 32
1797589974 32
1797589979 32
1797589984 32
1797589989 32
1797589994 32
1797589999 32
1797590004 32
1797590009 32
1797590014 32
1797590019 32
1797590024 32
1797590029 32
1797590034 32
1797590039 32
1797590044 32
```
</details>

---

