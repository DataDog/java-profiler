---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 19:42:42 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797467927 30
1797467932 30
1797467937 30
1797467942 30
1797467947 30
1797467952 30
1797467957 30
1797467962 30
1797467967 30
1797467972 30
1797467977 30
1797467982 30
1797467988 30
1797467993 30
1797467998 30
1797468003 30
1797468008 30
1797468013 30
1797468018 30
1797468023 30
```
</details>

---

