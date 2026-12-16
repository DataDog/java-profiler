---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 14:03:32 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 46-51 cores)</summary>

```
1797447421 46
1797447426 46
1797447431 46
1797447436 46
1797447441 46
1797447446 46
1797447451 46
1797447456 51
1797447461 51
1797447466 51
1797447471 51
1797447476 51
1797447481 51
1797447486 51
1797447491 51
1797447496 51
1797447501 51
1797447506 51
1797447511 51
1797447516 51
```
</details>

---

