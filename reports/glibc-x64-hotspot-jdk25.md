---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:21:02 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 57-78 cores)</summary>

```
1796843831 67
1796843836 67
1796843841 67
1796843846 67
1796843851 67
1796843856 67
1796843861 67
1796843866 67
1796843871 76
1796843876 76
1796843881 76
1796843886 78
1796843891 78
1796843896 78
1796843901 78
1796843906 78
1796843911 78
1796843916 61
1796843921 61
1796843926 61
```
</details>

---

