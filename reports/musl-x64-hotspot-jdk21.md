---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 09:03:42 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 61-66 cores)</summary>

```
1796997550 64
1796997555 64
1796997560 64
1796997565 64
1796997570 66
1796997575 66
1796997580 66
1796997585 66
1796997590 66
1796997595 66
1796997600 66
1796997605 66
1796997610 66
1796997615 63
1796997620 63
1796997625 61
1796997630 61
1796997635 61
1796997640 61
1796997645 61
```
</details>

---

