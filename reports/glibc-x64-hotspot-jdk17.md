---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 09:55:13 EST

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
| CPU Cores (start) | 58 |
| CPU Cores (end) | 67 |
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
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 58-73 cores)</summary>

```
1797259490 58
1797259495 58
1797259500 73
1797259505 73
1797259510 73
1797259515 73
1797259520 73
1797259525 73
1797259530 73
1797259535 73
1797259540 73
1797259545 73
1797259550 73
1797259555 73
1797259560 73
1797259565 73
1797259570 73
1797259575 73
1797259580 73
1797259585 73
```
</details>

---

