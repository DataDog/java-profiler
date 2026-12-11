---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 13:54:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 21-52 cores)</summary>

```
1797014973 25
1797014978 25
1797014983 25
1797014988 25
1797014993 25
1797014998 25
1797015003 25
1797015008 25
1797015013 25
1797015018 25
1797015023 25
1797015028 25
1797015033 21
1797015038 21
1797015043 52
1797015048 52
1797015053 52
1797015058 52
1797015063 52
1797015068 52
```
</details>

---

