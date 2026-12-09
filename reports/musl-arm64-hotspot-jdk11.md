---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 14:47:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 8 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796845397 42
1796845402 42
1796845407 47
1796845412 47
1796845417 47
1796845422 47
1796845427 47
1796845432 47
1796845437 47
1796845442 47
1796845447 47
1796845452 47
1796845457 47
1796845462 47
1796845467 42
1796845472 42
1796845477 42
1796845482 42
1796845487 42
1796845492 42
```
</details>

---

