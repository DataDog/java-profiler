---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 16:54:54 EST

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
| CPU Cores (start) | 96 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 12 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 12 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (2 unique values: 74-96 cores)</summary>

```
1797630406 96
1797630411 96
1797630416 96
1797630421 96
1797630426 96
1797630431 96
1797630436 96
1797630441 96
1797630446 74
1797630451 74
1797630456 74
1797630461 74
1797630466 74
1797630471 74
1797630476 74
1797630481 74
1797630486 74
1797630491 74
1797630496 74
1797630501 74
```
</details>

---

