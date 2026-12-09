---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:32:18 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 12 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 74-82 cores)</summary>

```
1796833509 76
1796833514 76
1796833519 76
1796833524 74
1796833529 74
1796833534 74
1796833539 80
1796833544 80
1796833549 82
1796833554 82
1796833559 82
1796833564 82
1796833569 82
1796833574 82
1796833579 82
1796833584 82
1796833589 82
1796833594 82
1796833599 82
1796833604 82
```
</details>

---

