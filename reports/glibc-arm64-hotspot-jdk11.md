---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 05:53:37 EST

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
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 9 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797590955 30
1797590960 30
1797590965 30
1797590970 30
1797590975 30
1797590980 30
1797590985 30
1797590990 30
1797590995 30
1797591000 30
1797591005 30
1797591010 30
1797591015 30
1797591020 30
1797591025 30
1797591030 30
1797591035 30
1797591040 30
1797591045 30
1797591050 30
```
</details>

---

