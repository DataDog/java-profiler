---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 08:27:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 38 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 8 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 38-64 cores)</summary>

```
1797427378 64
1797427383 64
1797427388 64
1797427393 64
1797427398 64
1797427403 64
1797427408 64
1797427413 64
1797427418 38
1797427423 38
1797427428 38
1797427433 38
1797427438 38
1797427443 38
1797427448 38
1797427453 38
1797427458 40
1797427463 40
1797427468 40
1797427473 40
```
</details>

---

