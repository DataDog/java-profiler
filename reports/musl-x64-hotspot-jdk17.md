---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 05:09:35 EST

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
| CPU Cores (start) | 87 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 57-87 cores)</summary>

```
1796983505 87
1796983510 87
1796983515 87
1796983520 87
1796983525 87
1796983530 87
1796983535 87
1796983540 87
1796983545 87
1796983550 87
1796983555 87
1796983560 87
1796983565 87
1796983570 87
1796983575 87
1796983580 87
1796983585 59
1796983590 59
1796983595 59
1796983600 59
```
</details>

---

