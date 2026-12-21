---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-20 20:33:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 6 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 68-96 cores)</summary>

```
1797816579 68
1797816584 68
1797816589 68
1797816594 68
1797816599 68
1797816604 96
1797816609 96
1797816614 96
1797816619 96
1797816624 96
1797816629 96
1797816634 96
1797816639 96
1797816644 96
1797816649 76
1797816654 76
1797816659 74
1797816664 74
1797816669 74
1797816674 74
```
</details>

---

