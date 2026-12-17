---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 07:33:31 EST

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
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 66-85 cores)</summary>

```
1797510539 66
1797510544 66
1797510549 66
1797510554 66
1797510559 66
1797510564 66
1797510569 85
1797510574 85
1797510579 85
1797510584 68
1797510589 68
1797510594 68
1797510599 68
1797510604 68
1797510609 68
1797510614 77
1797510619 77
1797510624 77
1797510629 77
1797510634 77
```
</details>

---

