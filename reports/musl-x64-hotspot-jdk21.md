---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 14:50:29 EST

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
| CPU Cores (start) | 87 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 12 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 6 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 74-87 cores)</summary>

```
1796759126 87
1796759131 87
1796759136 78
1796759141 78
1796759146 78
1796759151 78
1796759156 78
1796759161 78
1796759166 78
1796759171 78
1796759176 78
1796759181 78
1796759186 78
1796759191 76
1796759196 76
1796759201 76
1796759206 76
1796759211 76
1796759216 76
1796759221 76
```
</details>

---

