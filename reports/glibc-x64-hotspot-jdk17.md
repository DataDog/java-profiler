---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-01 11:37:22 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 12 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 70-96 cores)</summary>

```
1796142700 85
1796142705 87
1796142710 87
1796142715 87
1796142720 87
1796142725 87
1796142730 87
1796142735 87
1796142740 87
1796142745 87
1796142750 87
1796142755 87
1796142760 96
1796142765 96
1796142770 96
1796142775 70
1796142780 70
1796142785 70
1796142790 70
1796142795 70
```
</details>

---

