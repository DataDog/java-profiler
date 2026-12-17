---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 04:37:04 EST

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
| CPU Cores (start) | 58 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 49-58 cores)</summary>

```
1797499975 58
1797499980 58
1797499985 58
1797499990 58
1797499995 58
1797500000 58
1797500005 58
1797500010 58
1797500015 58
1797500020 58
1797500025 49
1797500030 49
1797500035 49
1797500040 49
1797500045 49
1797500050 49
1797500055 49
1797500060 49
1797500065 49
1797500070 49
```
</details>

---

