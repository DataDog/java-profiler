---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 11:02:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 46 |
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
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 46-58 cores)</summary>

```
1797436726 53
1797436731 53
1797436736 53
1797436741 53
1797436746 53
1797436751 53
1797436756 53
1797436761 53
1797436766 58
1797436771 58
1797436776 58
1797436781 58
1797436787 58
1797436792 58
1797436797 58
1797436802 58
1797436807 58
1797436812 58
1797436817 46
1797436822 46
```
</details>

---

