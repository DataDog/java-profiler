---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 04:23:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 24 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 23-32 cores)</summary>

```
1796980703 24
1796980708 24
1796980713 24
1796980718 24
1796980723 24
1796980728 24
1796980734 24
1796980739 24
1796980744 24
1796980749 24
1796980754 24
1796980759 24
1796980764 24
1796980769 24
1796980774 24
1796980779 24
1796980784 24
1796980789 32
1796980794 32
1796980799 23
```
</details>

---

