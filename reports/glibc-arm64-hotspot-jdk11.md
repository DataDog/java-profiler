---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 08:50:36 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 6 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797860825 32
1797860830 32
1797860835 32
1797860840 32
1797860845 32
1797860850 32
1797860855 32
1797860860 32
1797860865 32
1797860870 32
1797860875 32
1797860880 32
1797860885 32
1797860890 32
1797860895 32
1797860900 32
1797860905 32
1797860910 32
1797860915 32
1797860920 32
```
</details>

---

