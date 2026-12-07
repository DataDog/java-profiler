---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 06:30:19 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 777 |
| Sample Rate | 12.95/sec |
| Health Score | 809% |
| Threads | 9 |
| Allocations | 372 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 691 |
| Sample Rate | 11.52/sec |
| Health Score | 720% |
| Threads | 10 |
| Allocations | 529 |

<details>
<summary>CPU Timeline (5 unique values: 56-87 cores)</summary>

```
1796642724 56
1796642729 56
1796642734 56
1796642739 56
1796642744 56
1796642749 56
1796642754 56
1796642759 56
1796642764 56
1796642769 56
1796642774 56
1796642779 62
1796642784 62
1796642789 68
1796642794 68
1796642799 85
1796642804 85
1796642809 85
1796642814 85
1796642819 85
```
</details>

---

