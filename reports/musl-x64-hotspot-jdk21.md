---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 11:43:27 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 11 |
| Allocations | 83 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 67-84 cores)</summary>

```
1796920563 67
1796920568 67
1796920573 67
1796920578 67
1796920583 67
1796920588 67
1796920593 67
1796920598 67
1796920603 84
1796920608 84
1796920613 84
1796920618 84
1796920623 75
1796920628 75
1796920633 75
1796920638 73
1796920643 73
1796920648 73
1796920653 73
1796920658 73
```
</details>

---

