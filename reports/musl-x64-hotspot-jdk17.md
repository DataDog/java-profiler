---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 07:22:24 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 8 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 66-87 cores)</summary>

```
1797855427 66
1797855432 66
1797855437 66
1797855442 66
1797855447 66
1797855452 66
1797855457 66
1797855462 87
1797855467 87
1797855472 87
1797855477 70
1797855482 70
1797855487 70
1797855492 70
1797855497 70
1797855502 70
1797855507 70
1797855512 70
1797855517 70
1797855522 70
```
</details>

---

