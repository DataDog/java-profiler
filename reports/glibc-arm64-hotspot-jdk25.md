---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:02:17 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1797479898 59
1797479903 59
1797479908 59
1797479913 59
1797479918 59
1797479923 59
1797479928 59
1797479933 59
1797479938 59
1797479943 59
1797479949 44
1797479954 44
1797479959 44
1797479964 44
1797479969 44
1797479974 44
1797479979 44
1797479984 44
1797479989 44
1797479994 44
```
</details>

---

