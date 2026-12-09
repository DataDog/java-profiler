---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 04:41:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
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
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796808987 25
1796808992 25
1796808997 25
1796809002 25
1796809007 30
1796809012 30
1796809017 30
1796809022 30
1796809027 30
1796809032 30
1796809037 30
1796809042 30
1796809047 30
1796809052 30
1796809057 30
1796809062 30
1796809067 30
1796809072 30
1796809077 30
1796809082 30
```
</details>

---

