---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 04:37:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 22 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 22-29 cores)</summary>

```
1797499980 22
1797499985 22
1797499990 22
1797499995 25
1797500000 25
1797500005 25
1797500010 25
1797500015 25
1797500020 25
1797500025 25
1797500030 25
1797500035 25
1797500040 25
1797500045 29
1797500050 29
1797500055 29
1797500060 29
1797500065 25
1797500070 25
1797500075 25
```
</details>

---

