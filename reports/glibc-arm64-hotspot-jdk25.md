---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 06:35:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796902333 59
1796902338 59
1796902343 59
1796902348 59
1796902353 59
1796902358 59
1796902363 64
1796902368 64
1796902373 64
1796902378 64
1796902383 64
1796902388 64
1796902393 64
1796902398 64
1796902403 64
1796902408 59
1796902413 59
1796902418 59
1796902423 59
1796902428 59
```
</details>

---

