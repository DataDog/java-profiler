---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 07:47:33 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 9 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797943394 64
1797943399 64
1797943404 64
1797943409 64
1797943414 64
1797943419 64
1797943424 64
1797943429 64
1797943434 64
1797943439 64
1797943444 64
1797943449 64
1797943454 64
1797943459 64
1797943464 64
1797943469 64
1797943474 64
1797943479 64
1797943484 64
1797943489 64
```
</details>

---

