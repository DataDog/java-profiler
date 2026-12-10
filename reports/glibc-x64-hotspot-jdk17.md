---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 11:50:03 EST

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
| CPU Cores (start) | 51 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (6 unique values: 51-66 cores)</summary>

```
1796921217 51
1796921222 51
1796921227 51
1796921232 54
1796921237 54
1796921242 55
1796921247 55
1796921252 55
1796921257 55
1796921262 53
1796921267 53
1796921272 53
1796921277 53
1796921282 55
1796921287 55
1796921292 55
1796921297 61
1796921302 61
1796921307 61
1796921312 61
```
</details>

---

