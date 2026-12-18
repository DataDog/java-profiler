---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 04:09:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 45-51 cores)</summary>

```
1797584719 45
1797584724 45
1797584729 45
1797584734 49
1797584739 49
1797584744 49
1797584749 49
1797584754 49
1797584759 49
1797584764 49
1797584769 49
1797584774 49
1797584779 49
1797584784 49
1797584789 51
1797584794 51
1797584799 51
1797584804 51
1797584809 51
1797584814 51
```
</details>

---

