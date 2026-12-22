---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 05:56:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 20 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (6 unique values: 20-70 cores)</summary>

```
1797936755 66
1797936760 68
1797936765 68
1797936770 70
1797936775 70
1797936780 70
1797936785 70
1797936790 70
1797936795 40
1797936800 40
1797936805 40
1797936810 40
1797936815 40
1797936820 40
1797936825 40
1797936831 40
1797936836 40
1797936841 40
1797936846 40
1797936851 40
```
</details>

---

