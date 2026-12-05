---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-05 05:50:01 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 49-66 cores)</summary>

```
1796467599 49
1796467604 49
1796467609 49
1796467614 49
1796467619 49
1796467624 49
1796467629 49
1796467634 66
1796467639 66
1796467644 61
1796467649 61
1796467654 61
1796467659 61
1796467664 61
1796467669 61
1796467674 66
1796467679 66
1796467684 66
1796467690 66
1796467695 66
```
</details>

---

