---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 04:56:17 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797587519 46
1797587524 46
1797587529 46
1797587534 46
1797587539 46
1797587544 46
1797587549 46
1797587555 46
1797587560 46
1797587565 46
1797587570 46
1797587575 46
1797587580 64
1797587585 64
1797587590 64
1797587595 64
1797587600 64
1797587605 64
1797587610 64
1797587615 64
```
</details>

---

