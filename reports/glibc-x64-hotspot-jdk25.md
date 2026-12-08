---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 12:30:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 974 |
| Sample Rate | 16.23/sec |
| Health Score | 1014% |
| Threads | 14 |
| Allocations | 864 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1464 |
| Sample Rate | 24.40/sec |
| Health Score | 1525% |
| Threads | 18 |
| Allocations | 864 |

<details>
<summary>CPU Timeline (4 unique values: 41-63 cores)</summary>

```
1796750731 63
1796750736 63
1796750741 63
1796750746 63
1796750751 63
1796750756 63
1796750761 63
1796750766 63
1796750771 41
1796750776 41
1796750781 41
1796750786 41
1796750792 41
1796750797 41
1796750802 43
1796750807 43
1796750812 43
1796750817 41
1796750822 41
1796750827 41
```
</details>

---

