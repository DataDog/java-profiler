---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 11:44:27 EST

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
| CPU Cores (start) | 69 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 63-86 cores)</summary>

```
1797439040 69
1797439045 69
1797439050 69
1797439055 69
1797439060 69
1797439065 69
1797439070 69
1797439075 69
1797439080 69
1797439085 69
1797439090 69
1797439095 69
1797439100 69
1797439105 86
1797439110 86
1797439115 63
1797439120 63
1797439125 63
1797439130 63
1797439135 63
```
</details>

---

