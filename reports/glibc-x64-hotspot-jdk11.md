---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 05:56:45 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 28-70 cores)</summary>

```
1797936739 66
1797936744 66
1797936749 66
1797936754 66
1797936759 66
1797936764 68
1797936769 68
1797936774 70
1797936779 70
1797936784 70
1797936789 70
1797936794 40
1797936799 40
1797936804 40
1797936809 40
1797936814 40
1797936819 40
1797936824 40
1797936829 40
1797936834 40
```
</details>

---

