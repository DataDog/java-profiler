---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:58:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 44 |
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
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 44-64 cores)</summary>

```
1797004371 54
1797004376 59
1797004381 59
1797004386 59
1797004391 54
1797004396 54
1797004401 54
1797004406 54
1797004411 59
1797004416 59
1797004422 59
1797004427 59
1797004432 59
1797004437 59
1797004442 59
1797004447 59
1797004452 59
1797004457 59
1797004462 59
1797004467 64
```
</details>

---

