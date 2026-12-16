---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 15:26:24 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 11 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (2 unique values: 32-64 cores)</summary>

```
1797452520 32
1797452525 32
1797452530 32
1797452535 32
1797452540 32
1797452545 32
1797452550 32
1797452555 32
1797452560 32
1797452565 32
1797452570 32
1797452575 32
1797452580 32
1797452585 32
1797452590 32
1797452595 32
1797452600 64
1797452605 64
1797452610 64
1797452615 64
```
</details>

---

