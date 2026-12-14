---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 06:37:09 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (4 unique values: 36-64 cores)</summary>

```
1797247972 64
1797247977 46
1797247982 46
1797247987 41
1797247992 41
1797247997 41
1797248002 41
1797248007 41
1797248012 41
1797248017 41
1797248022 41
1797248027 41
1797248032 41
1797248037 41
1797248042 41
1797248047 41
1797248052 41
1797248057 41
1797248062 41
1797248067 41
```
</details>

---

