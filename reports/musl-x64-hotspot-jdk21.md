---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:02:09 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 42-59 cores)</summary>

```
1796925318 42
1796925323 42
1796925328 42
1796925333 59
1796925338 59
1796925343 42
1796925348 42
1796925353 42
1796925358 42
1796925363 42
1796925368 42
1796925373 42
1796925378 42
1796925383 42
1796925388 42
1796925393 42
1796925398 42
1796925403 42
1796925408 42
1796925413 42
```
</details>

---

