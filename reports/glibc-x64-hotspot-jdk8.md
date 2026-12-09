---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 11:46:39 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 150 |
| Sample Rate | 2.50/sec |
| Health Score | 156% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 13 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 68-78 cores)</summary>

```
1796834500 68
1796834505 69
1796834510 69
1796834515 69
1796834520 71
1796834525 71
1796834530 71
1796834535 71
1796834540 73
1796834545 73
1796834550 73
1796834555 73
1796834560 73
1796834565 73
1796834570 73
1796834575 70
1796834580 70
1796834585 78
1796834590 78
1796834595 78
```
</details>

---

