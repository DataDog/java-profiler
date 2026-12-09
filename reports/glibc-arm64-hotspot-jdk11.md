---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:02:05 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 45 |
| Sample Rate | 0.75/sec |
| Health Score | 47% |
| Threads | 10 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796831822 64
1796831827 64
1796831832 64
1796831837 64
1796831842 64
1796831847 64
1796831852 64
1796831857 64
1796831862 64
1796831867 64
1796831872 64
1796831877 64
1796831882 64
1796831887 64
1796831892 64
1796831897 64
1796831902 64
1796831907 64
1796831912 64
1796831917 64
```
</details>

---

