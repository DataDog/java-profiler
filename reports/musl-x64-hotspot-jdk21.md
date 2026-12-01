---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 09:38:39 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 11 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 52-66 cores)</summary>

```
1796135561 52
1796135566 52
1796135571 52
1796135576 52
1796135581 54
1796135586 54
1796135591 54
1796135596 54
1796135601 54
1796135606 54
1796135611 54
1796135616 54
1796135621 56
1796135626 56
1796135631 66
1796135636 66
1796135641 66
1796135646 66
1796135651 66
1796135656 66
```
</details>

---

