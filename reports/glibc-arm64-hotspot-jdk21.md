---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 06:57:06 EST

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
| CPU Cores (start) | 33 |
| CPU Cores (end) | 33 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 28-59 cores)</summary>

```
1796990046 33
1796990051 33
1796990056 33
1796990061 33
1796990066 33
1796990071 33
1796990076 33
1796990081 33
1796990086 33
1796990091 33
1796990096 33
1796990101 59
1796990106 59
1796990111 28
1796990116 28
1796990121 28
1796990126 28
1796990131 28
1796990136 28
1796990141 28
```
</details>

---

