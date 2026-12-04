---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-04 12:18:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 35 |
| CPU Cores (end) | 15 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 11 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 15-35 cores)</summary>

```
1796404432 35
1796404437 15
1796404442 15
1796404447 15
1796404452 15
1796404457 15
1796404462 15
1796404467 15
1796404472 15
1796404477 15
1796404482 15
1796404487 15
1796404492 15
1796404497 15
1796404502 15
1796404507 15
1796404512 15
1796404517 15
1796404522 15
1796404527 15
```
</details>

---

