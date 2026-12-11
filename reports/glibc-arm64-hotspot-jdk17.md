---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 07:18:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 46-64 cores)</summary>

```
1796991286 46
1796991291 46
1796991296 46
1796991301 46
1796991306 46
1796991311 46
1796991316 64
1796991321 64
1796991326 64
1796991331 64
1796991336 64
1796991341 64
1796991346 52
1796991351 52
1796991356 52
1796991361 52
1796991366 52
1796991371 52
1796991376 52
1796991381 52
```
</details>

---

