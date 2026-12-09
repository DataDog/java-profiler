---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:31:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 50 |
| Sample Rate | 0.83/sec |
| Health Score | 52% |
| Threads | 10 |
| Allocations | 33 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796833521 30
1796833526 30
1796833531 30
1796833536 30
1796833541 30
1796833546 30
1796833551 30
1796833556 30
1796833561 30
1796833566 30
1796833571 30
1796833576 30
1796833581 30
1796833586 30
1796833591 30
1796833596 30
1796833601 30
1796833606 30
1796833611 30
1796833616 30
```
</details>

---

