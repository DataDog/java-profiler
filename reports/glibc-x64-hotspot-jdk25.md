---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 14:51:10 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 52-73 cores)</summary>

```
1796672845 68
1796672850 68
1796672855 73
1796672860 73
1796672865 73
1796672870 73
1796672875 73
1796672880 73
1796672885 59
1796672890 59
1796672895 59
1796672900 59
1796672905 59
1796672910 59
1796672915 59
1796672920 59
1796672925 59
1796672930 59
1796672935 59
1796672940 59
```
</details>

---

