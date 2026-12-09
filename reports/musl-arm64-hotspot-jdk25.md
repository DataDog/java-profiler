---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:47:49 EST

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
| CPU Cores (start) | 19 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 8 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 17-47 cores)</summary>

```
1796845377 19
1796845382 19
1796845387 19
1796845392 19
1796845397 19
1796845402 19
1796845407 19
1796845412 19
1796845417 19
1796845422 19
1796845427 19
1796845432 19
1796845437 19
1796845442 19
1796845447 19
1796845452 19
1796845457 47
1796845462 47
1796845467 47
1796845472 47
```
</details>

---

