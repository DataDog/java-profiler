---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 12:13:11 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 11 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 70-77 cores)</summary>

```
1796663209 74
1796663214 74
1796663219 74
1796663224 74
1796663229 74
1796663234 74
1796663239 70
1796663244 70
1796663249 73
1796663254 73
1796663259 77
1796663264 77
1796663269 74
1796663274 74
1796663279 74
1796663284 74
1796663289 74
1796663294 74
1796663299 74
1796663304 76
```
</details>

---

