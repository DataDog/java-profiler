---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-30 00:08:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 35 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 11 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 35-58 cores)</summary>

```
1798606836 35
1798606841 35
1798606846 35
1798606851 35
1798606856 35
1798606861 37
1798606866 37
1798606871 37
1798606876 37
1798606881 37
1798606886 37
1798606891 37
1798606896 37
1798606901 37
1798606906 37
1798606911 37
1798606916 37
1798606921 37
1798606926 37
1798606931 37
```
</details>

---

