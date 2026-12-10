---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 09:50:03 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 12 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 59-61 cores)</summary>

```
1796913952 61
1796913957 61
1796913962 61
1796913967 61
1796913972 61
1796913977 59
1796913982 59
1796913987 59
1796913992 59
1796913997 59
1796914002 59
1796914007 59
1796914012 59
1796914017 59
1796914022 59
1796914027 59
1796914032 59
1796914037 59
1796914042 59
1796914047 59
```
</details>

---

