---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 13:39:54 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 36 |

<details>
<summary>CPU Timeline (3 unique values: 42-64 cores)</summary>

```
1796841333 64
1796841338 64
1796841343 64
1796841348 64
1796841353 64
1796841358 64
1796841363 64
1796841368 64
1796841373 64
1796841378 64
1796841383 64
1796841388 64
1796841393 64
1796841398 64
1796841403 64
1796841408 64
1796841413 47
1796841418 47
1796841423 47
1796841428 42
```
</details>

---

