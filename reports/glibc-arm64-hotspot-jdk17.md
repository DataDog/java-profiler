---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 06:37:53 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1191 |
| Sample Rate | 19.85/sec |
| Health Score | 1241% |
| Threads | 14 |
| Allocations | 754 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1421 |
| Sample Rate | 23.68/sec |
| Health Score | 1480% |
| Threads | 17 |
| Allocations | 822 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796815898 30
1796815903 30
1796815908 30
1796815913 30
1796815918 30
1796815923 30
1796815928 30
1796815933 30
1796815938 30
1796815943 30
1796815948 30
1796815953 30
1796815958 30
1796815963 30
1796815968 30
1796815973 30
1796815978 30
1796815983 30
1796815988 30
1796815993 25
```
</details>

---

