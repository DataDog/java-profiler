---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 11:43:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (2 unique values: 75-77 cores)</summary>

```
1796920576 77
1796920581 77
1796920586 77
1796920591 77
1796920596 77
1796920601 77
1796920606 77
1796920611 77
1796920616 77
1796920621 77
1796920626 77
1796920631 77
1796920636 77
1796920641 77
1796920646 77
1796920651 77
1796920656 75
1796920661 75
1796920666 75
1796920671 75
```
</details>

---

