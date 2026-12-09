---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:44:07 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 12 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (7 unique values: 34-64 cores)</summary>

```
1796776719 34
1796776724 36
1796776729 36
1796776734 64
1796776739 64
1796776744 64
1796776749 64
1796776754 44
1796776759 44
1796776764 40
1796776769 40
1796776774 40
1796776779 40
1796776784 40
1796776789 40
1796776794 40
1796776799 40
1796776804 42
1796776809 42
1796776814 42
```
</details>

---

