---
layout: default
title: glibc-arm64-openj9-jdk17
---

## glibc-arm64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-09 10:49:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 35 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 326 |
| Sample Rate | 5.43/sec |
| Health Score | 339% |
| Threads | 14 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 390 |
| Sample Rate | 6.50/sec |
| Health Score | 406% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (2 unique values: 35-52 cores)</summary>

```
1796831164 35
1796831169 35
1796831174 35
1796831179 35
1796831184 35
1796831189 35
1796831194 35
1796831199 35
1796831204 52
1796831209 52
1796831214 52
1796831219 52
1796831224 52
1796831229 52
1796831234 52
1796831239 52
1796831244 52
1796831249 52
1796831254 52
1796831259 52
```
</details>

---

