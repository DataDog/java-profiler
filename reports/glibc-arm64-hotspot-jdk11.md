---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:37:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 57 |
| Sample Rate | 0.95/sec |
| Health Score | 59% |
| Threads | 14 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (2 unique values: 41-46 cores)</summary>

```
1797269606 46
1797269611 46
1797269616 46
1797269621 46
1797269626 46
1797269631 46
1797269636 46
1797269641 46
1797269646 46
1797269651 46
1797269656 46
1797269661 46
1797269666 46
1797269671 46
1797269676 46
1797269681 46
1797269686 46
1797269691 46
1797269696 46
1797269701 46
```
</details>

---

