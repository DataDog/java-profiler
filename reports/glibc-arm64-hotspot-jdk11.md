---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 11:08:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 50-59 cores)</summary>

```
1796918589 50
1796918594 50
1796918599 50
1796918604 50
1796918609 50
1796918614 50
1796918619 54
1796918624 54
1796918629 54
1796918634 54
1796918639 59
1796918644 59
1796918649 59
1796918654 59
1796918659 59
1796918664 59
1796918669 59
1796918674 59
1796918679 59
1796918684 59
```
</details>

---

