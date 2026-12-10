---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:43:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 25-36 cores)</summary>

```
1796927899 31
1796927904 31
1796927909 31
1796927914 31
1796927919 31
1796927924 31
1796927929 31
1796927934 31
1796927939 31
1796927944 31
1796927949 31
1796927954 31
1796927959 28
1796927964 28
1796927969 36
1796927974 36
1796927979 36
1796927984 36
1796927989 36
1796927994 36
```
</details>

---

