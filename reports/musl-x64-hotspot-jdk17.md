---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-30 06:21:24 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 37-82 cores)</summary>

```
1798629427 50
1798629432 50
1798629437 50
1798629442 50
1798629447 50
1798629452 50
1798629457 50
1798629462 50
1798629467 50
1798629472 50
1798629477 50
1798629482 80
1798629487 80
1798629492 80
1798629497 80
1798629502 80
1798629507 82
1798629512 82
1798629517 37
1798629522 37
```
</details>

---

