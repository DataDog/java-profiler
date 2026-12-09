---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 14:16:56 EST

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
| CPU Cores (start) | 91 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 86 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 91-96 cores)</summary>

```
1796843565 91
1796843570 91
1796843575 91
1796843580 91
1796843585 91
1796843590 91
1796843595 91
1796843600 96
1796843605 96
1796843610 96
1796843615 96
1796843620 96
1796843625 96
1796843630 96
1796843635 96
1796843640 96
1796843645 96
1796843650 96
1796843655 96
1796843660 96
```
</details>

---

