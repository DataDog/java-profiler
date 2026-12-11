---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 10:58:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 74-78 cores)</summary>

```
1797004362 74
1797004367 76
1797004372 76
1797004377 76
1797004382 76
1797004387 76
1797004392 76
1797004397 76
1797004402 76
1797004407 76
1797004412 76
1797004417 76
1797004422 76
1797004427 76
1797004432 76
1797004437 76
1797004442 76
1797004447 76
1797004452 76
1797004457 78
```
</details>

---

