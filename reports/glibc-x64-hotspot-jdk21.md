---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2027-01-02 00:05:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 35 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 11 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 35-39 cores)</summary>

```
1798866165 35
1798866170 35
1798866175 35
1798866180 35
1798866185 35
1798866190 35
1798866195 35
1798866200 35
1798866205 35
1798866210 37
1798866215 37
1798866220 37
1798866225 37
1798866230 37
1798866235 37
1798866240 37
1798866245 37
1798866250 37
1798866255 37
1798866260 37
```
</details>

---

