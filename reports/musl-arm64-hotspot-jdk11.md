---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1547 |
| Sample Rate | 25.78/sec |
| Health Score | 1611% |
| Threads | 14 |
| Allocations | 858 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1802 |
| Sample Rate | 30.03/sec |
| Health Score | 1877% |
| Threads | 17 |
| Allocations | 882 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796825489 64
1796825494 64
1796825499 64
1796825504 64
1796825509 64
1796825514 64
1796825519 64
1796825524 64
1796825529 64
1796825534 64
1796825539 64
1796825544 64
1796825549 64
1796825554 64
1796825559 64
1796825564 64
1796825569 64
1796825574 64
1796825579 64
1796825584 64
```
</details>

---

