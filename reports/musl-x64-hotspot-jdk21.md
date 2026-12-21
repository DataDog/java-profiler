---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 08:58:06 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 57-61 cores)</summary>

```
1797861168 61
1797861173 61
1797861178 61
1797861183 61
1797861188 61
1797861193 61
1797861198 61
1797861203 61
1797861208 61
1797861213 61
1797861218 57
1797861223 57
1797861228 57
1797861233 57
1797861238 57
1797861243 57
1797861248 57
1797861253 57
1797861258 57
1797861263 57
```
</details>

---

