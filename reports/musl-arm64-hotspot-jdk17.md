---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-07 11:25:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1796660444 59
1796660449 59
1796660454 54
1796660459 54
1796660464 54
1796660469 54
1796660474 54
1796660479 54
1796660484 54
1796660489 54
1796660494 59
1796660499 59
1796660504 59
1796660509 59
1796660514 59
1796660519 59
1796660524 59
1796660529 59
1796660534 59
1796660539 59
```
</details>

---

