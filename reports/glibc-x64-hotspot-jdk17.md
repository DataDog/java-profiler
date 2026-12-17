---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 21:24:35 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 32-52 cores)</summary>

```
1797473945 52
1797473950 52
1797473955 52
1797473960 52
1797473965 52
1797473970 52
1797473975 32
1797473980 32
1797473985 32
1797473990 32
1797473995 32
1797474000 32
1797474005 32
1797474010 32
1797474015 32
1797474020 32
1797474025 32
1797474030 32
1797474035 41
1797474040 41
```
</details>

---

