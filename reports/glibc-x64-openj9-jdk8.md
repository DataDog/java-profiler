---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ❌ FAIL

**Date:** 2026-12-16 16:50:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 81 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 1 |
| Sample Rate | 0.02/sec |
| Health Score | 1% |
| Threads | 1 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 53-81 cores)</summary>

```
1797457560 81
1797457565 53
1797457570 53
1797457575 53
1797457580 53
1797457585 53
1797457590 53
1797457595 53
1797457600 53
1797457605 53
1797457610 53
1797457615 53
1797457620 53
1797457625 53
1797457630 53
1797457635 53
1797457640 53
1797457645 53
1797457650 53
1797457655 53
```
</details>

---

