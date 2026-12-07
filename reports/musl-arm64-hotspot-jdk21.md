---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 06:32:51 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 692 |
| Sample Rate | 11.53/sec |
| Health Score | 721% |
| Threads | 9 |
| Allocations | 369 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 15 |
| Allocations | 64 |

<details>
<summary>CPU Timeline (3 unique values: 47-59 cores)</summary>

```
1796642758 59
1796642763 59
1796642768 59
1796642773 59
1796642778 59
1796642783 59
1796642788 52
1796642793 52
1796642798 52
1796642803 52
1796642808 52
1796642813 52
1796642818 52
1796642823 52
1796642828 52
1796642833 52
1796642838 52
1796642843 52
1796642848 52
1796642853 52
```
</details>

---

