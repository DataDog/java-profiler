---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 10:15:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 21 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 21-44 cores)</summary>

```
1797865850 21
1797865855 21
1797865860 21
1797865865 42
1797865870 42
1797865875 42
1797865880 42
1797865885 42
1797865890 42
1797865895 42
1797865900 42
1797865905 42
1797865910 42
1797865915 42
1797865920 42
1797865925 42
1797865930 42
1797865935 42
1797865940 42
1797865945 42
```
</details>

---

