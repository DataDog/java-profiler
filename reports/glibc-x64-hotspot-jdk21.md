---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 14:50:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 12 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 77-87 cores)</summary>

```
1796759141 77
1796759146 77
1796759151 77
1796759156 77
1796759161 77
1796759166 77
1796759171 77
1796759176 77
1796759181 77
1796759186 77
1796759191 82
1796759196 82
1796759201 82
1796759206 82
1796759211 82
1796759216 82
1796759221 82
1796759226 82
1796759231 82
1796759236 80
```
</details>

---

