---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 11:33:51 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 40-47 cores)</summary>

```
1797870284 47
1797870289 47
1797870294 47
1797870299 47
1797870304 47
1797870309 47
1797870314 47
1797870319 47
1797870324 47
1797870329 47
1797870334 47
1797870339 47
1797870344 47
1797870349 47
1797870354 47
1797870359 45
1797870364 45
1797870369 45
1797870374 45
1797870379 40
```
</details>

---

