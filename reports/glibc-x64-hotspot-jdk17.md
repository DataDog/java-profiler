---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 09:37:42 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 54-66 cores)</summary>

```
1797604376 54
1797604381 54
1797604386 54
1797604391 63
1797604396 63
1797604401 61
1797604406 61
1797604411 61
1797604416 64
1797604421 64
1797604426 64
1797604431 64
1797604436 64
1797604441 64
1797604446 64
1797604451 64
1797604456 64
1797604461 64
1797604466 64
1797604471 64
```
</details>

---

