---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 16:47:38 EST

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
| CPU Cores (start) | 14 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (4 unique values: 14-52 cores)</summary>

```
1796852579 14
1796852584 34
1796852589 34
1796852594 34
1796852599 34
1796852604 22
1796852609 22
1796852614 22
1796852619 22
1796852624 22
1796852629 22
1796852634 22
1796852639 22
1796852644 22
1796852649 22
1796852654 22
1796852659 22
1796852664 22
1796852669 22
1796852674 22
```
</details>

---

