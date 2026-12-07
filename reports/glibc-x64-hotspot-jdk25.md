---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 05:58:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 80 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 64 |
| Sample Rate | 1.07/sec |
| Health Score | 67% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (1 unique values: 80-80 cores)</summary>

```
1796640719 80
1796640724 80
1796640729 80
1796640734 80
1796640739 80
1796640744 80
1796640749 80
1796640754 80
1796640759 80
1796640764 80
1796640769 80
1796640774 80
1796640779 80
1796640784 80
1796640789 80
1796640794 80
1796640799 80
1796640804 80
1796640809 80
1796640814 80
```
</details>

---

