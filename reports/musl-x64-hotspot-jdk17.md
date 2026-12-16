---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 06:35:32 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (5 unique values: 40-66 cores)</summary>

```
1797420553 66
1797420558 66
1797420563 66
1797420568 66
1797420573 66
1797420578 66
1797420583 66
1797420588 66
1797420593 66
1797420598 66
1797420603 66
1797420608 66
1797420613 66
1797420618 47
1797420623 47
1797420628 47
1797420633 47
1797420638 47
1797420643 47
1797420648 45
```
</details>

---

