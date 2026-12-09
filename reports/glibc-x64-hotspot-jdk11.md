---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 19:24:24 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 38 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 52-57 cores)</summary>

```
1796775641 52
1796775646 52
1796775651 52
1796775656 52
1796775661 52
1796775666 52
1796775671 52
1796775676 52
1796775682 55
1796775687 55
1796775692 55
1796775697 55
1796775702 55
1796775707 55
1796775712 55
1796775717 55
1796775722 57
1796775727 57
1796775732 57
1796775737 57
```
</details>

---

