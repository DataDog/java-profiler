---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 09:23:07 EST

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
| CPU Cores (start) | 55 |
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
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 44-55 cores)</summary>

```
1797862776 55
1797862781 55
1797862786 55
1797862791 55
1797862796 55
1797862801 44
1797862806 44
1797862811 44
1797862816 44
1797862821 44
1797862826 44
1797862831 44
1797862836 44
1797862841 44
1797862846 44
1797862851 51
1797862856 51
1797862861 51
1797862866 51
1797862871 51
```
</details>

---

