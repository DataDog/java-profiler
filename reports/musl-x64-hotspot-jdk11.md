---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 23:05:57 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 54-75 cores)</summary>

```
1797480126 57
1797480131 57
1797480136 57
1797480141 56
1797480146 56
1797480151 56
1797480156 56
1797480161 54
1797480166 54
1797480171 54
1797480176 54
1797480181 54
1797480186 55
1797480191 55
1797480196 55
1797480201 55
1797480206 55
1797480211 55
1797480216 55
1797480221 55
```
</details>

---

