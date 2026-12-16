---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 12:15:58 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 47-51 cores)</summary>

```
1797435740 47
1797435745 47
1797435750 47
1797435755 47
1797435760 49
1797435765 49
1797435770 49
1797435775 49
1797435780 49
1797435785 49
1797435790 49
1797435795 49
1797435800 51
1797435805 51
1797435810 51
1797435815 51
1797435820 51
1797435825 51
1797435830 51
1797435835 51
```
</details>

---

