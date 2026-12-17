---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 12:08:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 62-71 cores)</summary>

```
1797526939 62
1797526944 62
1797526950 62
1797526955 62
1797526960 62
1797526965 62
1797526970 62
1797526975 64
1797526980 64
1797526985 64
1797526990 64
1797526995 64
1797527000 64
1797527005 64
1797527010 64
1797527015 66
1797527020 66
1797527025 66
1797527030 66
1797527035 66
```
</details>

---

