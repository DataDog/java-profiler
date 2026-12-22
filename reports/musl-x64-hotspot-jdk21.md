---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:16:49 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 10 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 78-87 cores)</summary>

```
1797941488 78
1797941493 78
1797941498 78
1797941503 78
1797941508 87
1797941513 87
1797941518 87
1797941523 87
1797941528 87
1797941533 87
1797941538 87
1797941543 87
1797941548 87
1797941553 87
1797941558 87
1797941563 87
1797941568 87
1797941573 87
1797941578 87
1797941583 87
```
</details>

---

