---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 09:31:14 EST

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
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 44 |
| Sample Rate | 0.73/sec |
| Health Score | 46% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796912799 64
1796912804 64
1796912809 64
1796912814 64
1796912819 64
1796912824 64
1796912829 64
1796912834 64
1796912839 64
1796912844 64
1796912849 64
1796912854 64
1796912859 64
1796912864 64
1796912869 64
1796912874 64
1796912879 64
1796912884 64
1796912889 64
1796912894 64
```
</details>

---

