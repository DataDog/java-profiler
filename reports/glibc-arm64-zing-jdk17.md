---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-29 08:10:06 EST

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
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 197 |
| Sample Rate | 3.28/sec |
| Health Score | 205% |
| Threads | 8 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 8 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1798549615 64
1798549620 64
1798549625 64
1798549630 64
1798549635 64
1798549640 64
1798549645 64
1798549650 64
1798549655 64
1798549660 64
1798549665 64
1798549670 64
1798549675 64
1798549680 64
1798549685 64
1798549690 64
1798549695 64
1798549700 64
1798549705 64
1798549710 64
```
</details>

---

