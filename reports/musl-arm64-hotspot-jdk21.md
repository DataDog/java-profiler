---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 10:45:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797349279 46
1797349284 46
1797349289 46
1797349294 64
1797349299 64
1797349304 64
1797349309 64
1797349314 64
1797349319 64
1797349324 64
1797349329 64
1797349334 64
1797349339 64
1797349344 64
1797349349 64
1797349354 64
1797349359 64
1797349364 64
1797349369 64
1797349375 64
```
</details>

---

