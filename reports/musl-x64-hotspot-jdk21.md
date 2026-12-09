---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 17:52:14 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 13-32 cores)</summary>

```
1796856376 32
1796856381 32
1796856386 32
1796856391 32
1796856397 14
1796856402 14
1796856407 14
1796856412 14
1796856417 14
1796856422 14
1796856427 14
1796856432 14
1796856437 13
1796856442 13
1796856447 13
1796856452 13
1796856457 13
1796856462 13
1796856467 13
1796856472 13
```
</details>

---

