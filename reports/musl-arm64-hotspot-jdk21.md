---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 06:52:57 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 41-46 cores)</summary>

```
1796903327 41
1796903332 41
1796903337 41
1796903342 41
1796903347 41
1796903352 41
1796903357 41
1796903362 41
1796903367 41
1796903372 41
1796903377 41
1796903382 41
1796903387 41
1796903392 41
1796903397 41
1796903402 46
1796903407 46
1796903412 46
1796903417 41
1796903423 41
```
</details>

---

