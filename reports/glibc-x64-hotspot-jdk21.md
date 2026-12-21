---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:35:25 EST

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
| CPU Cores (start) | 69 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 67-74 cores)</summary>

```
1797877887 69
1797877892 69
1797877897 69
1797877902 69
1797877907 69
1797877912 69
1797877917 69
1797877922 69
1797877927 67
1797877932 67
1797877937 67
1797877942 67
1797877947 67
1797877952 67
1797877957 67
1797877962 72
1797877967 72
1797877972 72
1797877977 72
1797877982 74
```
</details>

---

