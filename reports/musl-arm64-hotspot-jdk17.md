---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 16:11:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1797627915 59
1797627920 59
1797627925 59
1797627930 59
1797627935 59
1797627940 59
1797627945 59
1797627950 59
1797627955 59
1797627960 59
1797627965 59
1797627970 59
1797627975 64
1797627980 64
1797627985 64
1797627990 64
1797627995 64
1797628000 64
1797628005 64
1797628010 64
```
</details>

---

