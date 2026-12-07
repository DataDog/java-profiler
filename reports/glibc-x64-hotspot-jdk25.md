---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 11:25:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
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
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 79-87 cores)</summary>

```
1796660477 79
1796660482 81
1796660487 81
1796660492 81
1796660497 81
1796660502 81
1796660507 81
1796660512 81
1796660517 81
1796660522 81
1796660527 81
1796660532 79
1796660537 79
1796660542 79
1796660547 79
1796660552 80
1796660557 80
1796660562 80
1796660567 87
1796660572 87
```
</details>

---

