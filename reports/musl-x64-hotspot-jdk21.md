---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 14:07:17 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 11 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 46-53 cores)</summary>

```
1796929351 50
1796929357 50
1796929362 50
1796929367 50
1796929372 50
1796929377 50
1796929382 50
1796929387 50
1796929392 50
1796929397 53
1796929402 53
1796929407 53
1796929412 53
1796929417 53
1796929422 53
1796929427 46
1796929432 46
1796929437 46
1796929442 46
1796929447 46
```
</details>

---

