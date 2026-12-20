---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-20 13:25:38 EST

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
| CPU Cores (start) | 79 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (5 unique values: 43-79 cores)</summary>

```
1797790852 79
1797790857 79
1797790862 79
1797790867 79
1797790872 79
1797790877 79
1797790882 77
1797790887 77
1797790892 77
1797790897 77
1797790902 77
1797790907 60
1797790912 60
1797790917 43
1797790922 43
1797790927 43
1797790932 43
1797790937 43
1797790942 43
1797790947 45
```
</details>

---

