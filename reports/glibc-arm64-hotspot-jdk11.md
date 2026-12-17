---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 08:09:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 28-57 cores)</summary>

```
1797512750 46
1797512755 46
1797512760 46
1797512765 46
1797512770 46
1797512775 41
1797512780 41
1797512785 41
1797512790 41
1797512795 41
1797512800 41
1797512805 41
1797512810 39
1797512815 39
1797512820 57
1797512825 57
1797512830 57
1797512835 57
1797512840 37
1797512845 37
```
</details>

---

