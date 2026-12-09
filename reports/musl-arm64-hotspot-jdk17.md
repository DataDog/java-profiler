---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 14:16:00 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796843431 64
1796843436 64
1796843441 64
1796843446 64
1796843451 64
1796843456 64
1796843461 64
1796843466 64
1796843471 64
1796843476 64
1796843481 64
1796843486 64
1796843491 64
1796843496 64
1796843501 64
1796843506 64
1796843511 64
1796843516 64
1796843521 64
1796843526 64
```
</details>

---

