---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 22:36:18 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 14 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (3 unique values: 43-64 cores)</summary>

```
1797478384 48
1797478389 48
1797478394 48
1797478399 48
1797478404 48
1797478409 48
1797478414 48
1797478419 48
1797478424 48
1797478429 48
1797478434 48
1797478439 48
1797478444 43
1797478449 43
1797478454 43
1797478459 43
1797478464 43
1797478469 43
1797478474 43
1797478479 43
```
</details>

---

