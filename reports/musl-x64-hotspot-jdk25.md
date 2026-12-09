---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 13:29:48 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 8 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 60-68 cores)</summary>

```
1796840685 68
1796840690 68
1796840695 68
1796840700 68
1796840705 68
1796840710 68
1796840715 68
1796840720 68
1796840725 68
1796840730 68
1796840736 60
1796840741 60
1796840746 60
1796840751 60
1796840756 60
1796840761 60
1796840766 60
1796840771 60
1796840776 60
1796840781 60
```
</details>

---

