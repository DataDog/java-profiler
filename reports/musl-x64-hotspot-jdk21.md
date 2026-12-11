---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:09:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 81 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 12 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 75-83 cores)</summary>

```
1796983488 81
1796983493 83
1796983498 83
1796983504 83
1796983509 83
1796983514 83
1796983519 83
1796983524 83
1796983529 83
1796983534 83
1796983539 83
1796983544 83
1796983549 83
1796983554 83
1796983559 83
1796983564 83
1796983569 83
1796983574 83
1796983579 83
1796983584 75
```
</details>

---

