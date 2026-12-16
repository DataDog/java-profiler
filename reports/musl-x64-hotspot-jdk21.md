---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 11:02:08 EST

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
| CPU Cores (start) | 62 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 62-81 cores)</summary>

```
1797436674 62
1797436679 62
1797436684 62
1797436689 62
1797436694 62
1797436699 81
1797436704 81
1797436709 76
1797436714 76
1797436719 76
1797436724 76
1797436729 76
1797436734 76
1797436739 78
1797436744 78
1797436749 78
1797436755 78
1797436760 78
1797436765 71
1797436770 71
```
</details>

---

