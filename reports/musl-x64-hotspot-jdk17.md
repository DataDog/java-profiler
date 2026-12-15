---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 11:40:36 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 55-64 cores)</summary>

```
1797352470 57
1797352475 57
1797352480 57
1797352485 57
1797352490 57
1797352495 57
1797352500 57
1797352505 57
1797352510 57
1797352515 57
1797352520 55
1797352525 55
1797352530 55
1797352535 55
1797352540 64
1797352545 64
1797352550 56
1797352555 56
1797352560 56
1797352565 56
```
</details>

---

