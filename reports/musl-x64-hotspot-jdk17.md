---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 09:54:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 10 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 76-85 cores)</summary>

```
1797259405 78
1797259410 78
1797259415 78
1797259420 78
1797259425 78
1797259430 78
1797259435 78
1797259440 78
1797259445 78
1797259450 76
1797259455 76
1797259460 76
1797259465 76
1797259470 76
1797259475 76
1797259481 78
1797259486 78
1797259491 78
1797259496 78
1797259501 78
```
</details>

---

