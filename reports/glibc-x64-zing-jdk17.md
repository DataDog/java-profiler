---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 07:31:57 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 24 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 8 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 24-50 cores)</summary>

```
1797942473 24
1797942478 24
1797942483 50
1797942488 50
1797942493 50
1797942498 50
1797942503 37
1797942508 37
1797942513 37
1797942518 37
1797942523 37
1797942528 37
1797942533 37
1797942538 28
1797942543 28
1797942548 24
1797942553 24
1797942558 26
1797942563 26
1797942568 26
```
</details>

---

