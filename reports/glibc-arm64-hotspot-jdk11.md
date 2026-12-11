---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 09:03:39 EST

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
| CPU Cores (start) | 60 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 8 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 10 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 60-64 cores)</summary>

```
1796997565 60
1796997570 60
1796997575 60
1796997580 60
1796997585 60
1796997590 60
1796997595 60
1796997600 60
1796997605 60
1796997610 60
1796997615 60
1796997620 60
1796997625 60
1796997630 60
1796997635 60
1796997640 60
1796997645 60
1796997650 60
1796997655 60
1796997660 60
```
</details>

---

