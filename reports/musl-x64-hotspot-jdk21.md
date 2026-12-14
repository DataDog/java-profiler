---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 17:27:06 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 77-85 cores)</summary>

```
1797286969 83
1797286974 85
1797286979 85
1797286984 85
1797286989 85
1797286994 85
1797286999 85
1797287004 80
1797287009 80
1797287014 80
1797287019 77
1797287024 77
1797287029 77
1797287034 77
1797287039 77
1797287044 77
1797287049 77
1797287054 77
1797287059 77
1797287064 77
```
</details>

---

