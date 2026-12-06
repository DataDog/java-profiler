---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-06 05:49:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 12 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 9 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 44-64 cores)</summary>

```
1796553954 44
1796553959 44
1796553964 44
1796553969 44
1796553974 44
1796553979 44
1796553984 44
1796553989 44
1796553994 44
1796553999 44
1796554004 44
1796554009 44
1796554014 44
1796554019 44
1796554024 44
1796554029 44
1796554034 44
1796554039 44
1796554044 44
1796554049 64
```
</details>

---

