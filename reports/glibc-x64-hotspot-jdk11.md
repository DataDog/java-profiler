---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 21:45:11 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 30-32 cores)</summary>

```
1797561692 30
1797561697 30
1797561702 30
1797561707 30
1797561712 30
1797561717 30
1797561722 30
1797561727 30
1797561732 30
1797561737 30
1797561742 30
1797561747 32
1797561752 32
1797561757 32
1797561762 32
1797561767 32
1797561772 32
1797561777 32
1797561782 32
1797561787 32
```
</details>

---

