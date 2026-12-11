---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:58:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (5 unique values: 71-78 cores)</summary>

```
1797004375 78
1797004380 78
1797004385 78
1797004390 78
1797004395 72
1797004400 72
1797004405 72
1797004410 72
1797004415 72
1797004420 72
1797004425 72
1797004430 72
1797004435 72
1797004440 72
1797004445 72
1797004450 72
1797004455 72
1797004460 72
1797004465 72
1797004470 75
```
</details>

---

