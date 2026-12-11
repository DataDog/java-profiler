---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 04:24:30 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 171 |
| Sample Rate | 2.85/sec |
| Health Score | 178% |
| Threads | 11 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 78-83 cores)</summary>

```
1796980726 83
1796980731 83
1796980736 83
1796980741 83
1796980746 83
1796980751 83
1796980756 83
1796980761 83
1796980766 83
1796980771 81
1796980776 81
1796980781 81
1796980786 81
1796980791 81
1796980796 81
1796980801 81
1796980806 81
1796980811 81
1796980816 81
1796980821 81
```
</details>

---

