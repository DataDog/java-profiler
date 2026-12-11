---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 12:18:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 21 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 21-52 cores)</summary>

```
1797009239 21
1797009244 21
1797009249 21
1797009254 21
1797009259 21
1797009264 21
1797009269 21
1797009274 21
1797009279 21
1797009284 21
1797009289 21
1797009294 21
1797009299 21
1797009304 21
1797009309 21
1797009314 21
1797009319 21
1797009324 21
1797009329 21
1797009334 52
```
</details>

---

