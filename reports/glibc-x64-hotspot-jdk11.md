---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 05:22:48 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 10 |
| Allocations | 42 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 46-87 cores)</summary>

```
1796984295 85
1796984300 85
1796984305 85
1796984310 87
1796984315 87
1796984320 87
1796984325 87
1796984330 87
1796984335 87
1796984340 87
1796984345 87
1796984350 87
1796984355 87
1796984360 87
1796984365 87
1796984370 59
1796984375 59
1796984380 59
1796984385 59
1796984390 59
```
</details>

---

