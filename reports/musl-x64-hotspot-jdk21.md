---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 21:22:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 9 |
| Allocations | 40 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 66-75 cores)</summary>

```
1796782694 75
1796782699 75
1796782704 75
1796782709 75
1796782714 75
1796782719 75
1796782724 75
1796782729 75
1796782734 75
1796782739 75
1796782744 75
1796782749 75
1796782754 75
1796782759 73
1796782764 73
1796782769 73
1796782774 73
1796782779 73
1796782784 73
1796782789 73
```
</details>

---

