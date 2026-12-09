---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 13:15:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 12 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796839884 64
1796839889 64
1796839894 64
1796839899 64
1796839904 64
1796839909 64
1796839914 64
1796839919 64
1796839924 64
1796839929 64
1796839934 64
1796839939 64
1796839944 64
1796839949 64
1796839954 64
1796839959 64
1796839964 64
1796839969 64
1796839974 64
1796839979 64
```
</details>

---

