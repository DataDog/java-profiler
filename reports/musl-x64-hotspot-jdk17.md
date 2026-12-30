---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-30 05:54:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 11 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 35-39 cores)</summary>

```
1798627756 39
1798627761 39
1798627766 39
1798627771 39
1798627776 39
1798627781 39
1798627786 37
1798627791 37
1798627796 37
1798627801 37
1798627806 35
1798627811 35
1798627816 35
1798627821 35
1798627826 37
1798627831 37
1798627836 37
1798627841 37
1798627846 37
1798627851 36
```
</details>

---

