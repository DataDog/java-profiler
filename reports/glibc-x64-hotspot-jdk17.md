---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-28 09:00:00 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 49-78 cores)</summary>

```
1798466071 49
1798466076 66
1798466081 66
1798466086 66
1798466091 66
1798466096 66
1798466101 66
1798466106 66
1798466111 66
1798466116 66
1798466121 66
1798466126 78
1798466131 78
1798466136 78
1798466141 78
1798466146 78
1798466151 78
1798466156 78
1798466161 78
1798466166 78
```
</details>

---

