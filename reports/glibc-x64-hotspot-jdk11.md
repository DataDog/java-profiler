---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 14:16:54 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (2 unique values: 80-82 cores)</summary>

```
1796843584 82
1796843589 82
1796843594 82
1796843599 82
1796843604 82
1796843609 82
1796843614 82
1796843619 80
1796843624 80
1796843629 80
1796843634 80
1796843639 80
1796843644 80
1796843649 80
1796843654 80
1796843659 80
1796843664 80
1796843669 80
1796843674 80
1796843679 80
```
</details>

---

