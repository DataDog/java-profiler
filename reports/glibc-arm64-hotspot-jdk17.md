---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:33:19 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 34-64 cores)</summary>

```
1796833708 34
1796833713 34
1796833718 64
1796833723 64
1796833728 64
1796833733 64
1796833738 34
1796833743 34
1796833748 34
1796833753 34
1796833758 34
1796833763 34
1796833768 34
1796833773 34
1796833778 34
1796833783 34
1796833788 34
1796833793 34
1796833798 34
1796833803 34
```
</details>

---

