---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:30:18 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 549 |
| Sample Rate | 9.15/sec |
| Health Score | 572% |
| Threads | 9 |
| Allocations | 392 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 618 |
| Sample Rate | 10.30/sec |
| Health Score | 644% |
| Threads | 10 |
| Allocations | 527 |

<details>
<summary>CPU Timeline (5 unique values: 56-87 cores)</summary>

```
1796642741 56
1796642746 56
1796642751 56
1796642756 56
1796642761 56
1796642766 56
1796642771 56
1796642776 62
1796642781 62
1796642786 68
1796642791 68
1796642796 85
1796642801 85
1796642806 85
1796642811 85
1796642816 85
1796642821 85
1796642826 85
1796642831 87
1796642836 87
```
</details>

---

