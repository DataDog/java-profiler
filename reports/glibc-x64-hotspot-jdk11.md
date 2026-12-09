---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 17:48:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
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
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1796856217 32
1796856222 32
1796856227 32
1796856232 32
1796856237 32
1796856242 32
1796856247 32
1796856252 32
1796856257 32
1796856262 32
1796856267 32
1796856272 32
1796856277 32
1796856282 32
1796856287 32
1796856292 32
1796856297 32
1796856302 32
1796856307 32
1796856312 32
```
</details>

---

