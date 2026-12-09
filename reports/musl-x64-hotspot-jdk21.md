---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 16:47:39 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 64-74 cores)</summary>

```
1796852570 66
1796852575 66
1796852580 66
1796852585 66
1796852590 64
1796852595 64
1796852600 64
1796852605 64
1796852610 64
1796852615 64
1796852620 64
1796852625 64
1796852630 64
1796852635 64
1796852640 64
1796852645 71
1796852650 71
1796852655 71
1796852660 71
1796852665 71
```
</details>

---

