---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 20:05:28 EST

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
| CPU Cores (start) | 96 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 9 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 94-96 cores)</summary>

```
1797469302 96
1797469307 96
1797469313 96
1797469318 96
1797469323 96
1797469328 96
1797469333 96
1797469338 96
1797469343 96
1797469348 96
1797469353 96
1797469358 96
1797469363 94
1797469368 94
1797469373 94
1797469378 94
1797469383 94
1797469388 94
1797469393 94
1797469398 94
```
</details>

---

