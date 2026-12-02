---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-02 00:03:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 6 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 3 |
| Sample Rate | 0.05/sec |
| Health Score | 3% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 60-69 cores)</summary>

```
1796187555 69
1796187560 69
1796187565 69
1796187570 69
1796187575 69
1796187580 60
1796187585 60
1796187590 60
1796187595 60
1796187600 60
1796187605 60
1796187610 60
1796187615 60
1796187620 60
1796187625 60
1796187630 60
1796187635 60
1796187640 60
1796187645 60
1796187650 60
```
</details>

---

