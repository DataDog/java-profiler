---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 10:15:29 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 9 |
| Allocations | 31 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 51-64 cores)</summary>

```
1797865835 64
1797865840 64
1797865845 64
1797865850 64
1797865855 62
1797865860 62
1797865865 62
1797865870 62
1797865875 62
1797865880 62
1797865885 60
1797865890 60
1797865895 60
1797865900 60
1797865905 60
1797865910 60
1797865915 60
1797865920 60
1797865925 60
1797865930 60
```
</details>

---

