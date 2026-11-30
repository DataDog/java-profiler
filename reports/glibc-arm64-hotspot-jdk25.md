---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-11-30 09:41:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1796049476 47
1796049481 47
1796049486 47
1796049491 47
1796049496 47
1796049501 47
1796049506 47
1796049511 47
1796049516 47
1796049521 47
1796049526 47
1796049531 64
1796049536 64
1796049541 64
1796049546 64
1796049551 64
1796049556 64
1796049561 64
1796049566 64
1796049571 64
```
</details>

---

