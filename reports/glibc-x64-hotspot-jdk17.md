---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-28 06:42:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 67-94 cores)</summary>

```
1798457793 84
1798457798 84
1798457803 84
1798457808 84
1798457813 84
1798457818 84
1798457823 84
1798457828 84
1798457833 84
1798457838 84
1798457843 84
1798457848 84
1798457853 84
1798457858 84
1798457863 84
1798457868 94
1798457873 94
1798457878 79
1798457883 79
1798457888 79
```
</details>

---

