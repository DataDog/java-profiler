---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 10:55:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 53-65 cores)</summary>

```
1797004283 63
1797004288 63
1797004293 63
1797004298 63
1797004303 65
1797004308 65
1797004313 65
1797004318 65
1797004323 65
1797004328 65
1797004333 65
1797004338 65
1797004343 53
1797004348 53
1797004353 55
1797004358 55
1797004363 55
1797004368 58
1797004373 58
1797004378 58
```
</details>

---

