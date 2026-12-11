---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 07:18:50 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 8 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 28-54 cores)</summary>

```
1796991273 52
1796991278 52
1796991283 52
1796991288 52
1796991293 52
1796991298 52
1796991303 52
1796991308 52
1796991313 54
1796991318 54
1796991323 52
1796991328 52
1796991333 52
1796991338 32
1796991343 32
1796991348 32
1796991353 32
1796991358 30
1796991363 30
1796991368 30
```
</details>

---

