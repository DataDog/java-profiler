---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 05:38:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 12 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (6 unique values: 35-62 cores)</summary>

```
1797589984 59
1797589989 59
1797589994 59
1797589999 59
1797590004 59
1797590009 62
1797590014 62
1797590019 62
1797590024 62
1797590029 60
1797590034 60
1797590039 60
1797590044 60
1797590049 60
1797590054 60
1797590059 60
1797590064 60
1797590069 60
1797590074 60
1797590079 60
```
</details>

---

