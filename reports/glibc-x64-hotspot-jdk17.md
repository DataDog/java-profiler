---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-29 05:14:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 8 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 39-63 cores)</summary>

```
1798538870 39
1798538875 39
1798538880 39
1798538885 39
1798538890 39
1798538895 39
1798538900 39
1798538905 39
1798538910 39
1798538915 39
1798538920 39
1798538925 39
1798538930 48
1798538935 48
1798538940 45
1798538945 45
1798538950 45
1798538955 45
1798538960 45
1798538965 45
```
</details>

---

