---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 12:56:56 EST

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
| CPU Cores (start) | 88 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (6 unique values: 78-90 cores)</summary>

```
1796752356 88
1796752361 88
1796752366 88
1796752371 88
1796752376 88
1796752381 88
1796752386 88
1796752391 88
1796752396 88
1796752401 88
1796752406 90
1796752411 90
1796752416 88
1796752421 88
1796752426 88
1796752431 88
1796752436 88
1796752441 86
1796752446 86
1796752451 86
```
</details>

---

