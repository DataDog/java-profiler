---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 10:51:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 13 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 67-80 cores)</summary>

```
1796917588 69
1796917593 69
1796917598 69
1796917603 67
1796917608 67
1796917613 67
1796917618 67
1796917623 69
1796917628 69
1796917633 69
1796917638 69
1796917643 69
1796917648 69
1796917653 69
1796917658 69
1796917663 69
1796917668 69
1796917673 69
1796917678 69
1796917683 69
```
</details>

---

