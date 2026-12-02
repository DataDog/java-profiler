---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 07:49:25 EST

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
| CPU Cores (start) | 35 |
| CPU Cores (end) | 15 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 56 |
| Sample Rate | 0.93/sec |
| Health Score | 58% |
| Threads | 8 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 15-35 cores)</summary>

```
1796215503 35
1796215508 35
1796215513 35
1796215518 35
1796215523 35
1796215528 35
1796215533 35
1796215538 35
1796215543 35
1796215548 35
1796215553 35
1796215558 35
1796215563 35
1796215568 35
1796215573 35
1796215578 35
1796215583 17
1796215588 17
1796215593 17
1796215598 17
```
</details>

---

