---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 14:59:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 49-69 cores)</summary>

```
1796932419 64
1796932424 64
1796932429 64
1796932434 64
1796932439 64
1796932444 64
1796932449 64
1796932454 64
1796932459 64
1796932464 64
1796932469 64
1796932474 64
1796932479 67
1796932484 67
1796932489 69
1796932494 69
1796932499 69
1796932504 49
1796932509 49
1796932514 49
```
</details>

---

