---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-30 05:54:02 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 48 |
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
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 9 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 48-64 cores)</summary>

```
1798627786 64
1798627791 64
1798627796 64
1798627801 64
1798627806 64
1798627811 64
1798627816 64
1798627821 64
1798627826 64
1798627831 64
1798627836 64
1798627841 64
1798627846 64
1798627851 64
1798627856 64
1798627861 64
1798627866 64
1798627871 64
1798627876 64
1798627881 64
```
</details>

---

