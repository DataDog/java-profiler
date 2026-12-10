---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 12:43:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 13 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 11 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 81-87 cores)</summary>

```
1796924351 83
1796924356 83
1796924361 83
1796924366 83
1796924371 83
1796924376 83
1796924381 83
1796924386 83
1796924391 83
1796924396 83
1796924401 83
1796924406 83
1796924411 83
1796924416 81
1796924421 81
1796924426 81
1796924431 81
1796924436 83
1796924441 83
1796924446 83
```
</details>

---

