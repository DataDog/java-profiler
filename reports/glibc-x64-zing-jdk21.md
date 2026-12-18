---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-18 16:07:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 7 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 46-57 cores)</summary>

```
1797627821 50
1797627826 55
1797627831 55
1797627836 55
1797627841 55
1797627846 55
1797627851 55
1797627856 55
1797627861 55
1797627866 55
1797627871 57
1797627876 57
1797627881 57
1797627886 57
1797627891 57
1797627896 57
1797627901 48
1797627906 48
1797627911 48
1797627916 48
```
</details>

---

