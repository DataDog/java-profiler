---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 06:29:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 11 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 10 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 11-46 cores)</summary>

```
1796901703 46
1796901708 46
1796901713 46
1796901718 46
1796901723 18
1796901728 18
1796901733 13
1796901738 13
1796901743 13
1796901748 13
1796901753 13
1796901758 13
1796901763 13
1796901768 13
1796901773 11
1796901778 11
1796901783 11
1796901788 11
1796901793 11
1796901798 11
```
</details>

---

