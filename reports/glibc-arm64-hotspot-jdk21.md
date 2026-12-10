---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 05:56:51 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796899976 64
1796899981 64
1796899986 64
1796899991 64
1796899996 64
1796900001 64
1796900006 64
1796900011 64
1796900016 64
1796900021 64
1796900026 64
1796900031 64
1796900036 64
1796900041 64
1796900046 64
1796900051 64
1796900056 64
1796900061 64
1796900066 64
1796900071 64
```
</details>

---

