---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 11:18:37 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 38 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 33-38 cores)</summary>

```
1797610441 38
1797610446 38
1797610451 33
1797610456 33
1797610461 33
1797610466 33
1797610471 33
1797610476 33
1797610481 33
1797610486 33
1797610491 33
1797610496 33
1797610501 33
1797610506 33
1797610511 33
1797610516 33
1797610521 38
1797610526 38
1797610531 38
1797610536 38
```
</details>

---

