---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 11:29:02 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 42-64 cores)</summary>

```
1797870276 42
1797870281 42
1797870286 42
1797870291 42
1797870296 42
1797870301 42
1797870306 42
1797870311 47
1797870316 47
1797870321 64
1797870326 64
1797870331 64
1797870336 59
1797870341 59
1797870346 59
1797870351 59
1797870356 59
1797870361 59
1797870366 59
1797870371 59
```
</details>

---

