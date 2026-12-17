---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 17:11:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 89 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 11 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 84-89 cores)</summary>

```
1797545283 89
1797545288 87
1797545293 87
1797545298 84
1797545303 84
1797545308 84
1797545313 84
1797545318 84
1797545323 87
1797545328 87
1797545333 87
1797545338 87
1797545343 87
1797545348 87
1797545353 87
1797545358 87
1797545363 87
1797545368 87
1797545373 89
1797545378 89
```
</details>

---

