---
layout: default
title: glibc-arm64-hotspot-jdk8
---

## glibc-arm64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-11-30 09:41:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 35 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 4 |
| Sample Rate | 0.07/sec |
| Health Score | 4% |
| Threads | 2 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (1 unique values: 35-35 cores)</summary>

```
1796049365 35
1796049370 35
1796049375 35
1796049380 35
1796049385 35
1796049390 35
1796049395 35
1796049400 35
1796049405 35
1796049410 35
1796049415 35
1796049420 35
1796049425 35
1796049430 35
1796049435 35
1796049440 35
1796049445 35
1796049450 35
1796049455 35
1796049460 35
```
</details>

---

