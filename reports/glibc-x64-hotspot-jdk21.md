---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 16:19:25 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 35-45 cores)</summary>

```
1797455745 41
1797455750 41
1797455755 41
1797455760 41
1797455765 41
1797455770 41
1797455775 43
1797455780 43
1797455785 43
1797455790 43
1797455795 43
1797455800 43
1797455805 43
1797455810 43
1797455815 43
1797455820 43
1797455825 45
1797455830 45
1797455835 45
1797455840 45
```
</details>

---

