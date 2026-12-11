---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 05:57:43 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 40-62 cores)</summary>

```
1796986444 40
1796986449 40
1796986454 40
1796986459 49
1796986464 49
1796986470 49
1796986475 49
1796986480 49
1796986485 49
1796986490 49
1796986495 49
1796986500 49
1796986505 49
1796986510 49
1796986515 47
1796986520 47
1796986525 62
1796986530 62
1796986535 53
1796986540 53
```
</details>

---

