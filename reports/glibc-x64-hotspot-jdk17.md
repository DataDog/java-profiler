---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2027-01-02 05:55:28 EST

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
| CPU Cores (start) | 11 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (2 unique values: 11-13 cores)</summary>

```
1798887059 11
1798887064 13
1798887069 13
1798887074 13
1798887079 13
1798887084 13
1798887089 13
1798887094 13
1798887099 13
1798887104 13
1798887109 13
1798887114 13
1798887119 13
1798887124 13
1798887129 13
1798887134 13
1798887139 13
1798887144 13
1798887149 13
1798887154 13
```
</details>

---

