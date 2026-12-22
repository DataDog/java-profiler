---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 06:01:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 87-96 cores)</summary>

```
1797936896 87
1797936901 87
1797936906 87
1797936911 87
1797936916 87
1797936921 87
1797936926 87
1797936931 87
1797936936 87
1797936941 87
1797936946 87
1797936951 87
1797936956 87
1797936961 87
1797936966 87
1797936971 87
1797936976 87
1797936981 96
1797936986 96
1797936991 96
```
</details>

---

