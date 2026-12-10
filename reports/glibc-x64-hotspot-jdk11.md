---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 15:37:43 EST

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
| CPU Cores (start) | 10 |
| CPU Cores (end) | 9 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 9-12 cores)</summary>

```
1796934796 10
1796934801 10
1796934806 10
1796934811 10
1796934816 10
1796934821 10
1796934826 10
1796934831 10
1796934836 10
1796934841 10
1796934846 10
1796934851 10
1796934856 10
1796934861 10
1796934866 10
1796934871 10
1796934876 10
1796934881 12
1796934886 12
1796934891 9
```
</details>

---

