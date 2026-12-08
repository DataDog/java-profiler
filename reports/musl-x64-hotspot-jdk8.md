---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 10:30:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1076 |
| Sample Rate | 17.93/sec |
| Health Score | 1121% |
| Threads | 12 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1090 |
| Sample Rate | 18.17/sec |
| Health Score | 1136% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 74-83 cores)</summary>

```
1796743529 76
1796743534 76
1796743539 76
1796743544 76
1796743549 76
1796743554 76
1796743559 74
1796743564 74
1796743569 74
1796743574 81
1796743579 81
1796743584 81
1796743589 81
1796743594 81
1796743599 81
1796743604 81
1796743609 81
1796743614 81
1796743619 83
1796743624 83
```
</details>

---

