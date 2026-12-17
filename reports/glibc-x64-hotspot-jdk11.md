---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 12:08:34 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 76-78 cores)</summary>

```
1797526955 78
1797526960 76
1797526965 76
1797526970 76
1797526975 76
1797526980 76
1797526985 76
1797526990 76
1797526995 76
1797527000 76
1797527005 76
1797527010 76
1797527015 76
1797527020 76
1797527025 76
1797527030 76
1797527035 76
1797527040 76
1797527045 76
1797527050 76
```
</details>

---

