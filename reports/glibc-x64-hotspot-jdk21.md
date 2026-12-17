---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 07:27:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 94 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 31-94 cores)</summary>

```
1797510251 94
1797510256 94
1797510261 49
1797510266 49
1797510271 51
1797510276 51
1797510281 51
1797510286 51
1797510291 51
1797510296 31
1797510301 31
1797510306 31
1797510311 31
1797510316 31
1797510321 31
1797510326 31
1797510331 31
1797510336 31
1797510341 31
1797510346 31
```
</details>

---

