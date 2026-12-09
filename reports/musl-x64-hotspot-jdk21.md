---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 17:49:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 12 |
| Allocations | 40 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 11 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 39-65 cores)</summary>

```
1796856366 39
1796856371 39
1796856376 55
1796856381 55
1796856386 55
1796856391 55
1796856396 55
1796856401 55
1796856406 55
1796856411 55
1796856416 55
1796856421 55
1796856426 55
1796856431 57
1796856437 57
1796856442 65
1796856447 65
1796856452 65
1796856457 65
1796856462 65
```
</details>

---

