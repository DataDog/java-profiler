---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 21:22:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 12 |
| Allocations | 33 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796782719 30
1796782724 30
1796782729 30
1796782734 30
1796782739 30
1796782744 30
1796782749 30
1796782754 30
1796782759 30
1796782764 30
1796782769 30
1796782774 30
1796782779 30
1796782784 30
1796782789 30
1796782794 30
1796782799 30
1796782804 30
1796782809 30
1796782814 30
```
</details>

---

