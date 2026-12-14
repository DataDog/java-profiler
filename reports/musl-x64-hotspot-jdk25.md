---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 11:30:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 64-71 cores)</summary>

```
1797265487 68
1797265492 66
1797265497 66
1797265502 66
1797265507 66
1797265512 68
1797265517 68
1797265522 68
1797265527 68
1797265532 68
1797265537 68
1797265542 68
1797265547 68
1797265552 68
1797265557 66
1797265562 66
1797265567 64
1797265572 64
1797265577 64
1797265582 64
```
</details>

---

