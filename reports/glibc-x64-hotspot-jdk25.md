---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 19:53:02 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 36 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 57-59 cores)</summary>

```
1796777331 57
1796777336 57
1796777341 57
1796777346 57
1796777351 57
1796777356 57
1796777361 57
1796777366 57
1796777371 57
1796777376 59
1796777381 59
1796777386 59
1796777391 59
1796777396 59
1796777401 59
1796777406 59
1796777411 59
1796777416 59
1796777421 59
1796777426 59
```
</details>

---

