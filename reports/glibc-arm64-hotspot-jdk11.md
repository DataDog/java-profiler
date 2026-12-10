---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 06:05:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 11 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 45 |
| Sample Rate | 0.75/sec |
| Health Score | 47% |
| Threads | 12 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1796900445 46
1796900450 46
1796900455 46
1796900460 46
1796900465 46
1796900470 46
1796900475 46
1796900480 46
1796900485 46
1796900490 46
1796900495 46
1796900500 46
1796900505 46
1796900510 46
1796900515 46
1796900520 46
1796900525 46
1796900530 46
1796900535 46
1796900540 46
```
</details>

---

