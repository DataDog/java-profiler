---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-08 12:30:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 290 |
| Sample Rate | 4.83/sec |
| Health Score | 302% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 342 |
| Sample Rate | 5.70/sec |
| Health Score | 356% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 58-62 cores)</summary>

```
1796750711 58
1796750716 60
1796750721 60
1796750726 60
1796750731 62
1796750736 62
1796750741 62
1796750746 62
1796750751 62
1796750756 62
1796750761 60
1796750766 60
1796750771 60
1796750776 60
1796750781 60
1796750786 60
1796750791 60
1796750796 60
1796750801 60
1796750806 60
```
</details>

---

