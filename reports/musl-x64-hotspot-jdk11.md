---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 12:30:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1604 |
| Sample Rate | 26.73/sec |
| Health Score | 1671% |
| Threads | 13 |
| Allocations | 717 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1770 |
| Sample Rate | 29.50/sec |
| Health Score | 1844% |
| Threads | 19 |
| Allocations | 840 |

<details>
<summary>CPU Timeline (2 unique values: 58-67 cores)</summary>

```
1796750694 58
1796750699 58
1796750704 58
1796750709 67
1796750714 67
1796750719 67
1796750724 67
1796750729 67
1796750734 67
1796750739 67
1796750744 67
1796750749 67
1796750754 67
1796750759 67
1796750764 67
1796750769 67
1796750774 67
1796750779 67
1796750784 67
1796750789 67
```
</details>

---

