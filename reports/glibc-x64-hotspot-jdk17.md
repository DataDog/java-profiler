---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 23:45:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 12 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 63-68 cores)</summary>

```
1797482548 68
1797482553 68
1797482558 68
1797482563 68
1797482568 68
1797482573 68
1797482578 68
1797482583 68
1797482588 68
1797482593 65
1797482598 65
1797482603 65
1797482608 65
1797482613 65
1797482618 65
1797482623 65
1797482628 65
1797482633 65
1797482638 65
1797482643 65
```
</details>

---

