---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 09:13:46 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 9 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 51-55 cores)</summary>

```
1797257389 55
1797257394 55
1797257399 55
1797257404 55
1797257409 55
1797257414 55
1797257419 55
1797257424 55
1797257429 55
1797257434 55
1797257439 55
1797257444 55
1797257449 53
1797257454 53
1797257459 53
1797257464 53
1797257469 53
1797257474 53
1797257479 53
1797257484 53
```
</details>

---

