---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 05:39:57 EST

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
| CPU Cores (start) | 29 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1345 |
| Sample Rate | 22.42/sec |
| Health Score | 1401% |
| Threads | 12 |
| Allocations | 926 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1472 |
| Sample Rate | 24.53/sec |
| Health Score | 1533% |
| Threads | 16 |
| Allocations | 950 |

<details>
<summary>CPU Timeline (2 unique values: 29-32 cores)</summary>

```
1796812386 29
1796812391 29
1796812396 32
1796812401 32
1796812406 32
1796812411 32
1796812416 32
1796812421 32
1796812426 32
1796812431 32
1796812436 32
1796812441 32
1796812446 32
1796812451 32
1796812456 32
1796812461 32
1796812466 32
1796812471 32
1796812476 32
1796812481 32
```
</details>

---

