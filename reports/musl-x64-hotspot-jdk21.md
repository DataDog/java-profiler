---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-29 05:53:00 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 12 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 20-28 cores)</summary>

```
1798541289 23
1798541294 23
1798541299 23
1798541304 23
1798541309 23
1798541314 23
1798541319 23
1798541324 23
1798541329 23
1798541334 23
1798541339 21
1798541344 21
1798541349 21
1798541354 21
1798541359 21
1798541364 21
1798541369 20
1798541374 20
1798541379 28
1798541384 28
```
</details>

---

