---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-16 11:49:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 9 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 70-90 cores)</summary>

```
1797439470 74
1797439475 74
1797439480 74
1797439485 74
1797439491 74
1797439496 72
1797439501 72
1797439506 72
1797439511 72
1797439516 72
1797439521 72
1797439526 72
1797439531 72
1797439536 72
1797439541 70
1797439546 70
1797439551 70
1797439556 70
1797439561 70
1797439566 70
```
</details>

---

