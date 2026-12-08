---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 12:30:48 EST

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
| CPU Cores (start) | 92 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1154 |
| Sample Rate | 19.23/sec |
| Health Score | 1202% |
| Threads | 14 |
| Allocations | 790 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1363 |
| Sample Rate | 22.72/sec |
| Health Score | 1420% |
| Threads | 17 |
| Allocations | 908 |

<details>
<summary>CPU Timeline (2 unique values: 77-92 cores)</summary>

```
1796750714 92
1796750719 92
1796750724 92
1796750729 92
1796750734 92
1796750739 92
1796750744 92
1796750749 92
1796750754 92
1796750759 92
1796750764 92
1796750769 92
1796750774 77
1796750779 77
1796750784 77
1796750789 77
1796750794 77
1796750799 77
1796750804 77
1796750809 77
```
</details>

---

