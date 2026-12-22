---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:16:48 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 50 |
| Sample Rate | 0.83/sec |
| Health Score | 52% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (4 unique values: 47-55 cores)</summary>

```
1797941512 55
1797941517 47
1797941522 47
1797941527 47
1797941532 47
1797941537 47
1797941542 47
1797941547 47
1797941552 47
1797941557 47
1797941562 47
1797941567 47
1797941572 47
1797941577 49
1797941582 49
1797941587 49
1797941592 49
1797941597 49
1797941602 49
1797941607 49
```
</details>

---

