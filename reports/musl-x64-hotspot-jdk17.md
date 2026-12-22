---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 08:23:15 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 9 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 73-94 cores)</summary>

```
1797945539 76
1797945544 76
1797945549 76
1797945554 76
1797945559 76
1797945564 76
1797945569 76
1797945574 76
1797945579 76
1797945584 85
1797945589 85
1797945594 85
1797945599 94
1797945604 94
1797945609 94
1797945614 94
1797945619 94
1797945624 94
1797945629 73
1797945634 73
```
</details>

---

