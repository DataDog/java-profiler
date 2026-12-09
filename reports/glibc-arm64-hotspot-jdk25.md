---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:32:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 16 |
| CPU Cores (end) | 10 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 59 |
| Sample Rate | 0.98/sec |
| Health Score | 61% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (5 unique values: 10-17 cores)</summary>

```
1796833501 16
1796833506 16
1796833511 16
1796833516 16
1796833521 16
1796833526 16
1796833531 17
1796833536 17
1796833541 16
1796833546 16
1796833551 16
1796833556 16
1796833561 16
1796833566 16
1796833571 14
1796833576 14
1796833581 14
1796833586 14
1796833591 14
1796833596 14
```
</details>

---

