---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:51:10 EST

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
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 10 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796917619 64
1796917624 64
1796917629 64
1796917634 64
1796917639 64
1796917644 64
1796917649 64
1796917654 64
1796917659 64
1796917664 64
1796917669 64
1796917674 64
1796917679 64
1796917685 64
1796917690 64
1796917695 64
1796917700 64
1796917705 64
1796917710 64
1796917715 64
```
</details>

---

