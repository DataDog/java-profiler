---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 06:00:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 6 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 29-32 cores)</summary>

```
1796727416 32
1796727421 32
1796727426 32
1796727431 32
1796727436 32
1796727441 32
1796727446 32
1796727451 32
1796727456 32
1796727461 32
1796727466 32
1796727471 32
1796727476 32
1796727481 32
1796727486 32
1796727491 32
1796727496 32
1796727501 32
1796727506 32
1796727511 29
```
</details>

---

