---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 06:24:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 7 |
| Allocations | 42 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 53 |
| Sample Rate | 0.88/sec |
| Health Score | 55% |
| Threads | 11 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 16-48 cores)</summary>

```
1797938426 48
1797938431 48
1797938436 48
1797938441 48
1797938446 48
1797938451 48
1797938456 48
1797938461 48
1797938466 48
1797938471 16
1797938476 16
1797938481 16
1797938486 16
1797938491 16
1797938496 16
1797938501 16
1797938506 16
1797938511 16
1797938516 16
1797938521 16
```
</details>

---

