---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 11:25:45 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (7 unique values: 34-67 cores)</summary>

```
1797956363 34
1797956368 34
1797956373 34
1797956378 34
1797956383 43
1797956388 43
1797956393 50
1797956398 50
1797956404 50
1797956409 52
1797956414 52
1797956419 52
1797956424 52
1797956429 52
1797956434 55
1797956439 55
1797956444 46
1797956449 46
1797956454 46
1797956459 46
```
</details>

---

