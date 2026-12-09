---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 16:31:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 38 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 39 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 38-53 cores)</summary>

```
1796851542 38
1796851547 38
1796851552 44
1796851557 44
1796851562 44
1796851567 44
1796851572 44
1796851577 44
1796851582 44
1796851587 44
1796851592 44
1796851597 44
1796851602 44
1796851607 44
1796851612 44
1796851617 44
1796851622 44
1796851627 44
1796851632 44
1796851637 44
```
</details>

---

