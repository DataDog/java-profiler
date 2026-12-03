---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-03 00:04:37 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 147 |
| Sample Rate | 2.45/sec |
| Health Score | 153% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 57-70 cores)</summary>

```
1796274041 57
1796274046 57
1796274051 57
1796274056 57
1796274061 65
1796274066 65
1796274071 65
1796274076 65
1796274081 65
1796274086 65
1796274091 70
1796274096 70
1796274101 70
1796274106 70
1796274111 70
1796274116 70
1796274121 70
1796274126 70
1796274131 70
1796274136 70
```
</details>

---

