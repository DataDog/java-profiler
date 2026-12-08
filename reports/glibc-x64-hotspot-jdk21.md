---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 10:30:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1489 |
| Sample Rate | 24.82/sec |
| Health Score | 1551% |
| Threads | 14 |
| Allocations | 824 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1629 |
| Sample Rate | 27.15/sec |
| Health Score | 1697% |
| Threads | 18 |
| Allocations | 761 |

<details>
<summary>CPU Timeline (3 unique values: 36-47 cores)</summary>

```
1796743618 36
1796743623 36
1796743628 36
1796743633 36
1796743638 36
1796743643 36
1796743648 36
1796743653 36
1796743658 36
1796743663 36
1796743668 36
1796743673 36
1796743678 36
1796743683 36
1796743688 36
1796743693 42
1796743698 42
1796743703 42
1796743708 42
1796743713 42
```
</details>

---

