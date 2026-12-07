---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 06:31:26 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 685 |
| Sample Rate | 11.42/sec |
| Health Score | 714% |
| Threads | 9 |
| Allocations | 397 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 755 |
| Sample Rate | 12.58/sec |
| Health Score | 786% |
| Threads | 11 |
| Allocations | 518 |

<details>
<summary>CPU Timeline (5 unique values: 46-68 cores)</summary>

```
1796642743 57
1796642748 57
1796642753 57
1796642758 57
1796642763 57
1796642768 57
1796642773 66
1796642778 66
1796642783 68
1796642788 68
1796642793 68
1796642798 48
1796642803 48
1796642808 48
1796642813 48
1796642818 48
1796642823 48
1796642828 48
1796642833 48
1796642838 48
```
</details>

---

