---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 01:08:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 39-59 cores)</summary>

```
1797487387 44
1797487392 44
1797487397 44
1797487402 44
1797487407 44
1797487412 44
1797487417 39
1797487422 39
1797487427 39
1797487432 39
1797487437 39
1797487442 59
1797487447 59
1797487453 59
1797487458 59
1797487463 43
1797487468 43
1797487473 48
1797487478 48
1797487483 48
```
</details>

---

