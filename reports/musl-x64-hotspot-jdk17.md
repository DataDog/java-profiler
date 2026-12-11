---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 10:55:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 32-75 cores)</summary>

```
1797004261 75
1797004266 75
1797004271 49
1797004276 49
1797004281 49
1797004286 49
1797004291 32
1797004296 32
1797004301 32
1797004306 32
1797004311 34
1797004316 34
1797004321 34
1797004326 32
1797004331 32
1797004336 32
1797004341 32
1797004346 32
1797004351 32
1797004356 32
```
</details>

---

