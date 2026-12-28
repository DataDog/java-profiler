---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-28 09:00:00 EST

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
| CPU Cores (start) | 26 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 26-36 cores)</summary>

```
1798466101 26
1798466106 29
1798466111 29
1798466116 29
1798466121 29
1798466126 29
1798466131 29
1798466136 29
1798466141 29
1798466146 29
1798466151 29
1798466156 29
1798466161 29
1798466166 29
1798466171 29
1798466176 29
1798466182 29
1798466187 29
1798466192 27
1798466197 27
```
</details>

---

