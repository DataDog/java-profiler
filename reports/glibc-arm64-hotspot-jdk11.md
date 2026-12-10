---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 06:24:22 EST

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
| CPU Cores (start) | 15 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 13-46 cores)</summary>

```
1796901624 15
1796901629 15
1796901634 15
1796901639 15
1796901644 15
1796901649 15
1796901654 15
1796901659 15
1796901664 15
1796901669 15
1796901674 15
1796901679 15
1796901684 15
1796901689 46
1796901694 46
1796901699 46
1796901704 46
1796901709 46
1796901714 46
1796901719 18
```
</details>

---

