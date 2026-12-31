---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-31 06:21:31 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 8 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 39-41 cores)</summary>

```
1798715782 39
1798715787 39
1798715792 39
1798715797 39
1798715802 39
1798715807 39
1798715812 39
1798715817 39
1798715822 39
1798715827 39
1798715832 39
1798715837 39
1798715842 39
1798715847 39
1798715852 41
1798715857 41
1798715862 41
1798715867 41
1798715872 39
1798715877 39
```
</details>

---

