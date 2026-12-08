---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 12:30:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1542 |
| Sample Rate | 25.70/sec |
| Health Score | 1606% |
| Threads | 13 |
| Allocations | 824 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1697 |
| Sample Rate | 28.28/sec |
| Health Score | 1768% |
| Threads | 16 |
| Allocations | 935 |

<details>
<summary>CPU Timeline (2 unique values: 34-64 cores)</summary>

```
1796750729 34
1796750734 34
1796750739 34
1796750744 34
1796750749 34
1796750754 34
1796750759 34
1796750764 34
1796750769 34
1796750774 34
1796750779 34
1796750784 34
1796750789 34
1796750794 34
1796750799 34
1796750804 34
1796750809 34
1796750814 34
1796750819 34
1796750824 34
```
</details>

---

