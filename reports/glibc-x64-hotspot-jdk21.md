---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 16:52:17 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 11 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 75-87 cores)</summary>

```
1797371214 75
1797371219 75
1797371224 77
1797371229 77
1797371234 77
1797371239 77
1797371244 77
1797371249 79
1797371254 79
1797371259 79
1797371264 79
1797371269 79
1797371274 79
1797371279 79
1797371284 79
1797371289 79
1797371294 79
1797371299 79
1797371304 87
1797371309 87
```
</details>

---

