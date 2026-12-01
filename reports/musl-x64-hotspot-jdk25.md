---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-01 06:24:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 90 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 90-94 cores)</summary>

```
1796123969 90
1796123974 90
1796123979 90
1796123984 90
1796123989 90
1796123994 90
1796123999 90
1796124004 90
1796124009 90
1796124014 90
1796124019 90
1796124024 92
1796124029 92
1796124034 94
1796124039 94
1796124044 94
1796124049 94
1796124054 94
1796124059 92
1796124064 92
```
</details>

---

