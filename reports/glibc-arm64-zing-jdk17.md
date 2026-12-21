---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 11:33:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 149 |
| Sample Rate | 2.48/sec |
| Health Score | 155% |
| Threads | 7 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 4 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 44-64 cores)</summary>

```
1797870448 64
1797870453 64
1797870458 64
1797870463 44
1797870468 44
1797870473 44
1797870478 44
1797870483 44
1797870488 44
1797870493 44
1797870498 44
1797870503 44
1797870508 44
1797870513 44
1797870518 44
1797870523 44
1797870528 44
1797870533 44
1797870538 44
1797870543 44
```
</details>

---

