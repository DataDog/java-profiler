---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 13:54:55 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 34 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 52-87 cores)</summary>

```
1797014965 52
1797014970 52
1797014975 61
1797014980 61
1797014985 61
1797014990 61
1797014995 61
1797015000 61
1797015005 61
1797015010 61
1797015015 64
1797015020 64
1797015025 64
1797015030 64
1797015035 64
1797015040 64
1797015045 64
1797015050 64
1797015055 64
1797015060 64
```
</details>

---

