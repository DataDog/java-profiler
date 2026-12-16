---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 08:27:09 EST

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
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 69-78 cores)</summary>

```
1797427348 75
1797427353 75
1797427358 73
1797427363 73
1797427368 73
1797427373 73
1797427378 73
1797427383 78
1797427388 78
1797427393 78
1797427398 78
1797427403 78
1797427408 78
1797427413 78
1797427418 78
1797427423 78
1797427428 69
1797427433 69
1797427438 71
1797427443 71
```
</details>

---

