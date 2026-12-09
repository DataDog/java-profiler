---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 14:47:48 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 14 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 12 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 83-87 cores)</summary>

```
1796845367 83
1796845372 83
1796845377 83
1796845382 83
1796845387 83
1796845392 85
1796845397 85
1796845402 85
1796845407 85
1796845412 85
1796845417 85
1796845422 85
1796845427 85
1796845432 85
1796845437 85
1796845442 85
1796845447 85
1796845452 85
1796845457 85
1796845462 85
```
</details>

---

