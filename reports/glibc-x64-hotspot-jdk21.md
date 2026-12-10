---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 11:07:19 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 67-75 cores)</summary>

```
1796918533 67
1796918538 67
1796918543 75
1796918548 75
1796918553 75
1796918558 75
1796918563 75
1796918568 75
1796918573 75
1796918578 75
1796918583 75
1796918588 75
1796918593 75
1796918598 75
1796918603 75
1796918608 75
1796918613 75
1796918618 75
1796918623 75
1796918628 75
```
</details>

---

