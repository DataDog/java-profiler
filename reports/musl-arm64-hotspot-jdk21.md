---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 12:01:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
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
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 9 |
| Allocations | 95 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796835414 30
1796835419 30
1796835424 30
1796835429 30
1796835434 30
1796835439 30
1796835444 30
1796835449 30
1796835454 30
1796835459 30
1796835464 30
1796835469 30
1796835474 30
1796835479 30
1796835485 30
1796835490 30
1796835495 30
1796835500 30
1796835505 30
1796835510 30
```
</details>

---

