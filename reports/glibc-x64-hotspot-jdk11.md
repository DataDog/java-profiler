---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 14:21:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 10 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1796843850 32
1796843855 32
1796843860 32
1796843865 32
1796843870 32
1796843875 32
1796843880 32
1796843885 32
1796843890 32
1796843895 32
1796843900 32
1796843905 32
1796843910 32
1796843915 32
1796843920 32
1796843925 32
1796843930 32
1796843935 32
1796843940 32
1796843945 32
```
</details>

---

