---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 09:10:57 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 12 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 36-59 cores)</summary>

```
1796911627 36
1796911632 36
1796911637 36
1796911642 36
1796911648 36
1796911653 36
1796911658 36
1796911663 36
1796911668 36
1796911673 36
1796911678 36
1796911683 36
1796911688 36
1796911693 41
1796911698 41
1796911703 41
1796911708 59
1796911713 59
1796911718 59
1796911723 59
```
</details>

---

