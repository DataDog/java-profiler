---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 08:40:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 74-83 cores)</summary>

```
1796909634 77
1796909639 77
1796909644 77
1796909649 77
1796909654 77
1796909659 77
1796909664 77
1796909669 77
1796909674 77
1796909679 77
1796909684 77
1796909689 77
1796909694 77
1796909699 83
1796909704 83
1796909709 83
1796909714 83
1796909719 83
1796909724 81
1796909729 81
```
</details>

---

