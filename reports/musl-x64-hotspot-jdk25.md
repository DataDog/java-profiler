---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:16:38 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 10 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 44-91 cores)</summary>

```
1797480695 49
1797480700 44
1797480705 44
1797480710 44
1797480715 44
1797480720 44
1797480725 44
1797480730 44
1797480735 44
1797480740 44
1797480746 44
1797480751 44
1797480756 44
1797480761 44
1797480766 44
1797480771 91
1797480776 91
1797480781 91
1797480786 91
1797480791 91
```
</details>

---

