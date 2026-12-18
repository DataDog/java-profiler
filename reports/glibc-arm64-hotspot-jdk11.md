---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 09:36:43 EST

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
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797604353 30
1797604358 30
1797604363 30
1797604368 30
1797604373 30
1797604378 30
1797604383 30
1797604388 30
1797604393 30
1797604398 30
1797604403 30
1797604408 30
1797604413 30
1797604418 30
1797604423 30
1797604428 30
1797604433 30
1797604438 30
1797604443 30
1797604448 30
```
</details>

---

