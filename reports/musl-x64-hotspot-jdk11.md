---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 06:37:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 29 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 27-38 cores)</summary>

```
1797247963 29
1797247968 29
1797247973 29
1797247978 27
1797247983 27
1797247988 27
1797247993 27
1797247998 27
1797248003 27
1797248008 27
1797248013 27
1797248018 27
1797248023 27
1797248028 27
1797248033 27
1797248038 27
1797248043 27
1797248048 27
1797248053 27
1797248058 27
```
</details>

---

