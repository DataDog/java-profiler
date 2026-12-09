---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 19:12:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 20 |
| CPU Cores (end) | 27 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 8 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 20-32 cores)</summary>

```
1796774897 20
1796774902 20
1796774907 32
1796774912 32
1796774917 32
1796774922 32
1796774927 30
1796774932 30
1796774937 30
1796774942 30
1796774947 30
1796774952 30
1796774957 30
1796774962 30
1796774967 30
1796774972 32
1796774977 32
1796774982 32
1796774987 32
1796774992 27
```
</details>

---

