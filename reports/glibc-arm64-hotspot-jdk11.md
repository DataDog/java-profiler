---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:49:21 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 12 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796834658 30
1796834663 30
1796834668 30
1796834673 30
1796834678 30
1796834683 30
1796834688 30
1796834693 30
1796834698 30
1796834703 30
1796834708 30
1796834713 30
1796834718 30
1796834723 30
1796834728 30
1796834733 30
1796834738 30
1796834743 30
1796834748 30
1796834753 30
```
</details>

---

