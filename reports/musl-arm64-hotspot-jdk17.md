---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 10:51:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1796917593 46
1796917598 46
1796917603 46
1796917608 46
1796917613 46
1796917618 46
1796917623 46
1796917628 46
1796917633 46
1796917638 46
1796917643 46
1796917648 46
1796917653 46
1796917658 46
1796917663 64
1796917668 64
1796917673 64
1796917678 64
1796917683 64
1796917688 64
```
</details>

---

