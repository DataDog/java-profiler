---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 13:45:02 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797446393 32
1797446398 32
1797446403 32
1797446408 32
1797446413 32
1797446418 32
1797446423 32
1797446428 32
1797446433 32
1797446438 32
1797446443 32
1797446448 32
1797446453 32
1797446458 32
1797446463 32
1797446468 32
1797446473 32
1797446478 32
1797446483 32
1797446488 32
```
</details>

---

