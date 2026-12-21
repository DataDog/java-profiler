---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:19:38 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 13 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1797876740 47
1797876745 47
1797876750 47
1797876755 47
1797876760 47
1797876765 47
1797876770 47
1797876775 47
1797876780 47
1797876785 47
1797876790 47
1797876795 47
1797876800 47
1797876805 47
1797876810 47
1797876815 47
1797876820 47
1797876825 47
1797876830 64
1797876835 64
```
</details>

---

