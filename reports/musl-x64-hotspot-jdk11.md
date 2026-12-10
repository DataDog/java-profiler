---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 11:50:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 158 |
| Sample Rate | 2.63/sec |
| Health Score | 164% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 42 |
| Sample Rate | 0.70/sec |
| Health Score | 44% |
| Threads | 11 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 68-77 cores)</summary>

```
1796921149 73
1796921154 73
1796921159 75
1796921164 75
1796921169 75
1796921174 75
1796921179 75
1796921184 75
1796921189 75
1796921194 75
1796921199 77
1796921204 77
1796921209 77
1796921214 77
1796921219 77
1796921224 77
1796921229 77
1796921234 77
1796921239 77
1796921244 77
```
</details>

---

