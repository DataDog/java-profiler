---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 10:15:22 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 34-46 cores)</summary>

```
1796915431 41
1796915436 41
1796915441 41
1796915446 41
1796915451 46
1796915456 46
1796915461 34
1796915466 34
1796915471 34
1796915476 34
1796915481 34
1796915486 34
1796915491 34
1796915496 34
1796915501 34
1796915506 34
1796915511 34
1796915516 34
1796915521 34
1796915526 34
```
</details>

---

