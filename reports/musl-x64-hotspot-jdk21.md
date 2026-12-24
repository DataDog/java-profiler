---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-24 00:04:50 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (4 unique values: 39-75 cores)</summary>

```
1798088449 39
1798088454 39
1798088459 39
1798088464 39
1798088469 39
1798088474 39
1798088479 39
1798088484 39
1798088489 57
1798088494 57
1798088499 66
1798088504 66
1798088509 66
1798088514 75
1798088519 75
1798088524 75
1798088529 75
1798088534 75
1798088539 75
1798088544 75
```
</details>

---

