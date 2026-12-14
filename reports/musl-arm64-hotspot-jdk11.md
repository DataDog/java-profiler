---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 09:43:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 7 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 13 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1797258957 59
1797258962 59
1797258967 59
1797258972 59
1797258977 59
1797258982 59
1797258987 59
1797258992 59
1797258997 59
1797259002 59
1797259007 59
1797259012 59
1797259017 59
1797259022 59
1797259027 59
1797259032 59
1797259038 54
1797259043 54
1797259048 54
1797259053 54
```
</details>

---

