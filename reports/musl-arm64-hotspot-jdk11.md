---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 11:22:54 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 8 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 47 |
| Sample Rate | 0.78/sec |
| Health Score | 49% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797610655 32
1797610660 32
1797610665 32
1797610670 32
1797610675 32
1797610680 32
1797610685 32
1797610690 32
1797610695 32
1797610700 32
1797610705 32
1797610710 32
1797610715 32
1797610720 32
1797610725 32
1797610730 32
1797610735 32
1797610740 32
1797610745 32
1797610750 32
```
</details>

---

