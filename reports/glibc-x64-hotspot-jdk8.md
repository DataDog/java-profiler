---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-12-23 05:52:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 79 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 145 |
| Sample Rate | 2.42/sec |
| Health Score | 151% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 1 |
| Sample Rate | 0.02/sec |
| Health Score | 1% |
| Threads | 1 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 79-87 cores)</summary>

```
1798022882 79
1798022887 79
1798022892 79
1798022897 79
1798022902 79
1798022907 79
1798022912 79
1798022917 79
1798022922 79
1798022927 79
1798022932 79
1798022937 79
1798022942 79
1798022947 79
1798022952 79
1798022957 87
1798022962 87
1798022967 87
1798022972 87
1798022977 87
```
</details>

---

