---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 06:57:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 10 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 45-59 cores)</summary>

```
1797508378 45
1797508383 45
1797508388 45
1797508393 45
1797508398 45
1797508403 45
1797508408 45
1797508413 45
1797508418 45
1797508423 45
1797508428 45
1797508433 50
1797508438 50
1797508443 59
1797508448 59
1797508453 59
1797508458 59
1797508463 59
1797508468 59
1797508474 59
```
</details>

---

