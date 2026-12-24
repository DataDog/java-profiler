---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-24 00:04:49 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 10 |
| Allocations | 27 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 39-75 cores)</summary>

```
1798088476 39
1798088481 39
1798088486 39
1798088491 57
1798088496 57
1798088501 66
1798088506 66
1798088511 75
1798088516 75
1798088521 75
1798088526 75
1798088531 75
1798088536 75
1798088541 75
1798088546 75
1798088551 75
1798088556 75
1798088561 75
1798088566 75
1798088571 75
```
</details>

---

