---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 12:23:28 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 74-83 cores)</summary>

```
1797873189 74
1797873194 74
1797873199 74
1797873204 74
1797873209 74
1797873214 74
1797873219 74
1797873224 74
1797873229 74
1797873234 74
1797873239 74
1797873244 74
1797873249 74
1797873254 74
1797873259 83
1797873264 83
1797873269 83
1797873274 83
1797873279 83
1797873284 75
```
</details>

---

