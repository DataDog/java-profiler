---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:49:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 58-68 cores)</summary>

```
1796834675 58
1796834680 58
1796834685 60
1796834690 60
1796834695 60
1796834700 60
1796834705 60
1796834710 60
1796834715 60
1796834720 60
1796834725 60
1796834730 60
1796834735 60
1796834740 60
1796834745 60
1796834750 60
1796834755 60
1796834760 62
1796834765 62
1796834770 62
```
</details>

---

