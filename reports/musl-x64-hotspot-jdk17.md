---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 12:30:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1312 |
| Sample Rate | 21.87/sec |
| Health Score | 1367% |
| Threads | 14 |
| Allocations | 732 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1412 |
| Sample Rate | 23.53/sec |
| Health Score | 1471% |
| Threads | 17 |
| Allocations | 836 |

<details>
<summary>CPU Timeline (2 unique values: 71-73 cores)</summary>

```
1796750714 73
1796750719 73
1796750724 73
1796750729 73
1796750734 73
1796750739 73
1796750744 73
1796750749 73
1796750754 73
1796750759 71
1796750764 71
1796750769 71
1796750774 71
1796750779 71
1796750784 71
1796750789 71
1796750794 71
1796750799 71
1796750804 71
1796750809 71
```
</details>

---

