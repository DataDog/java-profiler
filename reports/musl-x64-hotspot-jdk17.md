---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:12:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 10 |
| Allocations | 44 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 48-67 cores)</summary>

```
1796774893 48
1796774898 48
1796774903 48
1796774908 65
1796774913 65
1796774918 65
1796774923 65
1796774928 65
1796774933 65
1796774938 65
1796774943 65
1796774948 65
1796774953 65
1796774958 65
1796774963 65
1796774968 65
1796774973 65
1796774978 65
1796774983 65
1796774988 65
```
</details>

---

