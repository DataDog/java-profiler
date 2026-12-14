---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 09:55:13 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 12 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 4 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 84-86 cores)</summary>

```
1797259495 85
1797259500 86
1797259505 86
1797259510 86
1797259515 86
1797259520 86
1797259525 86
1797259530 86
1797259535 86
1797259540 86
1797259545 86
1797259550 86
1797259555 84
1797259560 84
1797259565 84
1797259570 84
1797259575 86
1797259580 86
1797259585 86
1797259590 86
```
</details>

---

