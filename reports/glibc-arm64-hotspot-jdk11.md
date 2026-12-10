---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:54:33 EST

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
| CPU Cores (start) | 24 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (1 unique values: 24-24 cores)</summary>

```
1796917673 24
1796917678 24
1796917683 24
1796917688 24
1796917693 24
1796917698 24
1796917703 24
1796917708 24
1796917713 24
1796917718 24
1796917723 24
1796917728 24
1796917733 24
1796917738 24
1796917743 24
1796917748 24
1796917753 24
1796917758 24
1796917763 24
1796917768 24
```
</details>

---

