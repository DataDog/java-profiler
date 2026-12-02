---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 00:03:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 153 |
| Sample Rate | 2.55/sec |
| Health Score | 159% |
| Threads | 12 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 59-87 cores)</summary>

```
1796187618 59
1796187623 59
1796187628 59
1796187633 59
1796187638 87
1796187643 87
1796187648 87
1796187653 87
1796187658 87
1796187663 87
1796187668 87
1796187673 87
1796187678 87
1796187683 87
1796187688 87
1796187693 87
1796187698 87
1796187703 87
1796187708 87
1796187713 85
```
</details>

---

