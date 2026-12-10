---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 13:56:33 EST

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
| CPU Cores (start) | 9 |
| CPU Cores (end) | 10 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 11 |
| Allocations | 34 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 9-12 cores)</summary>

```
1796928750 9
1796928755 9
1796928760 9
1796928765 9
1796928770 9
1796928775 9
1796928780 9
1796928785 9
1796928790 9
1796928795 12
1796928800 12
1796928805 12
1796928810 12
1796928815 12
1796928820 12
1796928825 12
1796928830 12
1796928835 12
1796928840 12
1796928845 10
```
</details>

---

