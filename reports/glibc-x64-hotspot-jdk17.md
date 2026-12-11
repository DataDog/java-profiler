---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 04:35:44 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (5 unique values: 66-94 cores)</summary>

```
1796981384 66
1796981389 66
1796981394 66
1796981399 66
1796981404 66
1796981409 66
1796981414 66
1796981419 94
1796981424 94
1796981429 73
1796981434 73
1796981439 73
1796981444 73
1796981449 73
1796981454 73
1796981459 68
1796981464 68
1796981469 70
1796981474 70
1796981479 70
```
</details>

---

