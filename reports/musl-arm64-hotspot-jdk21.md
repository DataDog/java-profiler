---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 15:03:30 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 8 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 39-44 cores)</summary>

```
1796673540 39
1796673545 39
1796673550 39
1796673555 39
1796673560 39
1796673565 39
1796673570 39
1796673575 39
1796673580 39
1796673585 39
1796673590 39
1796673595 39
1796673600 39
1796673605 39
1796673610 39
1796673615 44
1796673620 44
1796673625 44
1796673630 44
1796673635 44
```
</details>

---

