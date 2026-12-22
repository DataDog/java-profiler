---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 10:43:25 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 48-57 cores)</summary>

```
1797953924 48
1797953929 48
1797953934 48
1797953939 48
1797953944 50
1797953949 50
1797953954 48
1797953959 48
1797953964 48
1797953969 48
1797953974 48
1797953979 48
1797953984 48
1797953989 48
1797953994 48
1797953999 48
1797954004 48
1797954009 57
1797954014 57
1797954019 48
```
</details>

---

