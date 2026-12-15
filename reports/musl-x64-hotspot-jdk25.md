---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 11:40:36 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 57-87 cores)</summary>

```
1797352509 68
1797352514 68
1797352519 68
1797352524 68
1797352529 68
1797352534 87
1797352539 87
1797352544 59
1797352549 59
1797352554 59
1797352559 59
1797352564 59
1797352569 59
1797352574 59
1797352579 59
1797352584 59
1797352589 59
1797352594 59
1797352599 59
1797352604 59
```
</details>

---

