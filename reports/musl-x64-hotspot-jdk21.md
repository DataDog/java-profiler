---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:31:58 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (4 unique values: 39-54 cores)</summary>

```
1797942444 39
1797942449 39
1797942454 39
1797942459 41
1797942464 41
1797942469 41
1797942474 45
1797942479 45
1797942484 45
1797942489 45
1797942494 45
1797942499 45
1797942504 45
1797942509 45
1797942514 45
1797942519 45
1797942524 45
1797942529 45
1797942534 54
1797942539 54
```
</details>

---

