---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 08:03:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 9 |
| Allocations | 42 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 73-77 cores)</summary>

```
1796993908 77
1796993913 77
1796993918 77
1796993923 77
1796993928 77
1796993933 75
1796993938 75
1796993943 75
1796993948 75
1796993953 73
1796993958 73
1796993963 73
1796993968 73
1796993973 73
1796993978 73
1796993983 73
1796993988 73
1796993993 73
1796993998 73
1796994003 77
```
</details>

---

