---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 12:29:43 EST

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
| CPU Cores (start) | 80 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 11 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 46-89 cores)</summary>

```
1797614736 80
1797614741 89
1797614746 89
1797614751 63
1797614756 63
1797614761 63
1797614766 63
1797614771 63
1797614776 63
1797614781 63
1797614786 63
1797614791 63
1797614796 46
1797614801 46
1797614806 46
1797614811 46
1797614816 46
1797614821 46
1797614826 46
1797614831 46
```
</details>

---

