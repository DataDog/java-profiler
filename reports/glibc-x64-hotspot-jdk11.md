---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-30 05:54:03 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 11 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 82-90 cores)</summary>

```
1798627758 82
1798627763 82
1798627768 82
1798627773 82
1798627778 82
1798627783 82
1798627788 82
1798627793 82
1798627798 82
1798627803 82
1798627808 82
1798627813 82
1798627818 82
1798627823 90
1798627828 90
1798627833 90
1798627838 90
1798627843 90
1798627848 90
1798627853 90
```
</details>

---

