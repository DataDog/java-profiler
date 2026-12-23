---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-23 05:52:34 EST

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
| CPU Cores (start) | 53 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 9 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 7 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 53-74 cores)</summary>

```
1798022871 53
1798022876 53
1798022881 53
1798022886 53
1798022891 53
1798022896 53
1798022901 53
1798022906 53
1798022911 53
1798022916 53
1798022921 53
1798022926 53
1798022931 53
1798022936 53
1798022941 53
1798022946 53
1798022951 53
1798022956 62
1798022961 62
1798022966 62
```
</details>

---

