---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 06:57:06 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 43-61 cores)</summary>

```
1796990009 54
1796990014 54
1796990019 54
1796990024 54
1796990029 54
1796990034 54
1796990039 54
1796990044 54
1796990049 54
1796990054 54
1796990059 52
1796990064 52
1796990069 61
1796990074 61
1796990079 61
1796990084 43
1796990089 43
1796990094 43
1796990099 43
1796990104 43
```
</details>

---

