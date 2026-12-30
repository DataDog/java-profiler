---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-30 05:54:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 62-71 cores)</summary>

```
1798627806 62
1798627811 62
1798627816 62
1798627821 62
1798627826 62
1798627831 62
1798627836 62
1798627841 62
1798627846 71
1798627851 71
1798627856 71
1798627861 71
1798627866 71
1798627871 69
1798627876 69
1798627881 69
1798627886 69
1798627891 67
1798627896 67
1798627901 67
```
</details>

---

