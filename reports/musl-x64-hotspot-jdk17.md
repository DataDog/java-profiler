---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:45:31 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 42-48 cores)</summary>

```
1796834450 42
1796834455 42
1796834460 42
1796834465 48
1796834470 48
1796834475 46
1796834480 46
1796834485 46
1796834490 46
1796834495 46
1796834500 46
1796834505 46
1796834510 46
1796834515 46
1796834520 46
1796834525 46
1796834530 46
1796834535 46
1796834540 46
1796834545 46
```
</details>

---

