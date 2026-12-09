---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 20 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1258 |
| Sample Rate | 20.97/sec |
| Health Score | 1311% |
| Threads | 14 |
| Allocations | 717 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1546 |
| Sample Rate | 25.77/sec |
| Health Score | 1611% |
| Threads | 18 |
| Allocations | 795 |

<details>
<summary>CPU Timeline (2 unique values: 20-25 cores)</summary>

```
1796815896 25
1796815901 25
1796815906 25
1796815911 25
1796815916 25
1796815921 25
1796815926 25
1796815931 25
1796815936 25
1796815941 25
1796815946 25
1796815951 25
1796815956 25
1796815961 25
1796815966 25
1796815971 25
1796815976 25
1796815981 20
1796815986 20
1796815991 20
```
</details>

---

