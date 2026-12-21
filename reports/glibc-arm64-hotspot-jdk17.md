---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 11:48:46 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 23-31 cores)</summary>

```
1797871370 28
1797871375 28
1797871380 28
1797871385 28
1797871390 28
1797871395 28
1797871400 28
1797871405 28
1797871410 28
1797871415 28
1797871420 28
1797871425 28
1797871430 28
1797871435 28
1797871440 23
1797871445 23
1797871450 23
1797871455 23
1797871460 31
1797871465 31
```
</details>

---

