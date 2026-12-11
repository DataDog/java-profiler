---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 09:03:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 8 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 45-53 cores)</summary>

```
1796997565 47
1796997570 47
1796997575 47
1796997580 47
1796997585 47
1796997590 47
1796997595 45
1796997600 45
1796997605 45
1796997610 45
1796997615 45
1796997620 45
1796997625 53
1796997630 53
1796997635 53
1796997640 53
1796997645 53
1796997650 53
1796997655 53
1796997660 53
```
</details>

---

