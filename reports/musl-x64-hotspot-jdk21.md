---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-02 07:49:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 8 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 66-94 cores)</summary>

```
1796215489 68
1796215494 68
1796215499 68
1796215504 68
1796215509 68
1796215515 68
1796215520 68
1796215525 68
1796215530 66
1796215535 66
1796215540 66
1796215545 66
1796215550 66
1796215555 66
1796215560 66
1796215565 66
1796215570 66
1796215575 66
1796215580 66
1796215585 94
```
</details>

---

