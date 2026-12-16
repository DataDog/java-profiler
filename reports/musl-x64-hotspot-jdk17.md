---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 08:27:10 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (7 unique values: 45-69 cores)</summary>

```
1797427334 64
1797427339 62
1797427344 62
1797427349 62
1797427354 62
1797427359 62
1797427364 60
1797427369 60
1797427374 60
1797427379 60
1797427384 60
1797427389 60
1797427394 60
1797427399 60
1797427404 60
1797427409 58
1797427414 58
1797427419 67
1797427424 67
1797427429 67
```
</details>

---

