---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 19:47:25 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 12 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 55-59 cores)</summary>

```
1796863392 55
1796863397 57
1796863402 57
1796863407 57
1796863412 57
1796863417 57
1796863422 57
1796863427 57
1796863432 57
1796863437 57
1796863442 57
1796863447 57
1796863452 57
1796863457 57
1796863462 57
1796863467 55
1796863472 55
1796863477 55
1796863482 55
1796863487 57
```
</details>

---

