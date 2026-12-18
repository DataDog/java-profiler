---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 06:53:42 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 64-73 cores)</summary>

```
1797594548 64
1797594553 64
1797594558 64
1797594563 64
1797594568 64
1797594573 64
1797594578 64
1797594583 64
1797594588 64
1797594593 64
1797594599 73
1797594604 73
1797594609 73
1797594614 65
1797594619 65
1797594624 65
1797594629 65
1797594634 65
1797594639 65
1797594644 65
```
</details>

---

