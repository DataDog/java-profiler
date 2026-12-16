---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 18:32:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 13 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 52-96 cores)</summary>

```
1797463650 52
1797463655 52
1797463660 52
1797463665 52
1797463670 72
1797463675 72
1797463680 72
1797463685 72
1797463690 75
1797463695 75
1797463700 75
1797463705 75
1797463710 75
1797463715 75
1797463721 75
1797463726 75
1797463731 75
1797463736 75
1797463741 75
1797463746 96
```
</details>

---

