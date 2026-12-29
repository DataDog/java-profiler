---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-29 05:52:59 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 6 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 38-50 cores)</summary>

```
1798541306 45
1798541311 45
1798541316 45
1798541321 45
1798541326 45
1798541331 50
1798541336 50
1798541341 50
1798541346 50
1798541351 50
1798541356 50
1798541361 50
1798541366 50
1798541371 50
1798541376 38
1798541381 38
1798541386 38
1798541391 38
1798541396 38
1798541401 38
```
</details>

---

