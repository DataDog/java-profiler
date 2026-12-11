---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:43:44 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 61-77 cores)</summary>

```
1797003518 61
1797003523 61
1797003528 61
1797003533 61
1797003538 61
1797003543 61
1797003548 61
1797003553 61
1797003558 61
1797003563 61
1797003568 61
1797003573 61
1797003578 77
1797003583 77
1797003588 77
1797003593 77
1797003598 72
1797003603 72
1797003608 72
1797003613 72
```
</details>

---

