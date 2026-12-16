---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 12:15:58 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 142 |
| Sample Rate | 2.37/sec |
| Health Score | 148% |
| Threads | 12 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 63-74 cores)</summary>

```
1797435741 63
1797435746 65
1797435751 65
1797435756 65
1797435761 65
1797435766 65
1797435771 65
1797435776 65
1797435781 65
1797435786 65
1797435791 65
1797435796 65
1797435801 74
1797435806 74
1797435811 65
1797435816 65
1797435821 65
1797435826 66
1797435831 66
1797435836 66
```
</details>

---

