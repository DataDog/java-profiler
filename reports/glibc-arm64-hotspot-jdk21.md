---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 14:07:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 13 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 8 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 44-46 cores)</summary>

```
1796929451 46
1796929456 46
1796929461 46
1796929466 46
1796929471 46
1796929476 46
1796929481 46
1796929486 44
1796929491 44
1796929496 44
1796929501 44
1796929506 44
1796929511 44
1796929516 44
1796929521 44
1796929526 44
1796929531 44
1796929536 44
1796929541 44
1796929546 44
```
</details>

---

