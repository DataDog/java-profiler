---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 10:24:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 44 |
| Sample Rate | 0.73/sec |
| Health Score | 46% |
| Threads | 12 |
| Allocations | 38 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797607194 64
1797607199 64
1797607204 64
1797607209 64
1797607214 64
1797607219 64
1797607224 64
1797607229 64
1797607234 64
1797607239 64
1797607244 64
1797607249 64
1797607254 64
1797607259 64
1797607264 64
1797607269 64
1797607274 64
1797607279 64
1797607284 64
1797607289 64
```
</details>

---

