---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 14:51:49 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 13 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 34-56 cores)</summary>

```
1797277618 34
1797277623 34
1797277628 34
1797277633 34
1797277638 34
1797277643 34
1797277648 34
1797277653 34
1797277658 34
1797277663 34
1797277668 34
1797277673 36
1797277678 36
1797277683 36
1797277688 36
1797277693 36
1797277698 36
1797277703 56
1797277708 56
1797277713 56
```
</details>

---

