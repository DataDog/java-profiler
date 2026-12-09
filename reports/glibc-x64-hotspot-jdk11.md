---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 13:29:47 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 35-43 cores)</summary>

```
1796840679 43
1796840684 35
1796840689 35
1796840694 35
1796840699 37
1796840704 37
1796840709 37
1796840714 37
1796840719 37
1796840724 37
1796840729 37
1796840734 37
1796840739 37
1796840744 37
1796840749 37
1796840754 37
1796840759 37
1796840764 37
1796840769 37
1796840774 37
```
</details>

---

