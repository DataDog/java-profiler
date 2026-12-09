---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:12:10 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 8 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796774949 64
1796774954 64
1796774959 64
1796774964 64
1796774969 64
1796774974 64
1796774979 64
1796774984 64
1796774989 64
1796774994 64
1796774999 64
1796775004 64
1796775009 64
1796775014 64
1796775019 64
1796775024 64
1796775029 64
1796775034 64
1796775039 64
1796775044 64
```
</details>

---

