---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 10:58:27 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 12 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 49-57 cores)</summary>

```
1797004403 57
1797004408 57
1797004413 57
1797004418 57
1797004423 49
1797004428 49
1797004433 49
1797004438 49
1797004443 49
1797004448 49
1797004453 49
1797004458 51
1797004463 51
1797004468 51
1797004473 51
1797004478 51
1797004483 51
1797004488 51
1797004493 51
1797004498 51
```
</details>

---

