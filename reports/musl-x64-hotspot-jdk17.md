---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 12:59:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 72 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 68-72 cores)</summary>

```
1797443594 72
1797443599 72
1797443604 68
1797443609 68
1797443614 68
1797443619 68
1797443624 70
1797443629 70
1797443634 68
1797443639 68
1797443644 68
1797443649 68
1797443654 68
1797443659 68
1797443664 68
1797443669 68
1797443674 70
1797443679 70
1797443684 70
1797443689 70
```
</details>

---

