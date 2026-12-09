---
layout: default
title: musl-arm64-hotspot-jdk8
---

## musl-arm64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 931 |
| Sample Rate | 15.52/sec |
| Health Score | 970% |
| Threads | 13 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1108 |
| Sample Rate | 18.47/sec |
| Health Score | 1154% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1796815898 44
1796815903 44
1796815908 44
1796815913 44
1796815918 44
1796815923 44
1796815928 44
1796815933 44
1796815938 44
1796815943 44
1796815948 44
1796815953 44
1796815958 39
1796815963 39
1796815968 39
1796815973 59
1796815978 59
1796815983 59
1796815988 59
1796815993 59
```
</details>

---

