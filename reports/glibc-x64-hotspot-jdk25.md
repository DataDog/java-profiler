---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:55:47 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 7 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 35-58 cores)</summary>

```
1797004275 56
1797004280 56
1797004285 56
1797004290 56
1797004295 58
1797004300 58
1797004305 58
1797004310 58
1797004315 58
1797004320 58
1797004325 58
1797004330 58
1797004335 58
1797004340 58
1797004345 56
1797004350 56
1797004355 56
1797004360 56
1797004365 35
1797004370 35
```
</details>

---

