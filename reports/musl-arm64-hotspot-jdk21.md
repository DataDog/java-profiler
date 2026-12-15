---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 14:27:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 36-59 cores)</summary>

```
1797362559 36
1797362564 36
1797362569 36
1797362574 41
1797362579 41
1797362584 41
1797362589 41
1797362594 41
1797362599 41
1797362604 59
1797362609 59
1797362614 59
1797362619 59
1797362624 59
1797362629 59
1797362634 59
1797362639 59
1797362644 59
1797362649 54
1797362654 54
```
</details>

---

