---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 192 |
| Sample Rate | 3.20/sec |
| Health Score | 200% |
| Threads | 12 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 195 |
| Sample Rate | 3.25/sec |
| Health Score | 203% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 56-62 cores)</summary>

```
1796815908 58
1796815913 58
1796815918 58
1796815923 58
1796815928 58
1796815933 58
1796815938 58
1796815943 58
1796815948 58
1796815953 58
1796815958 56
1796815963 56
1796815968 56
1796815973 56
1796815978 56
1796815983 56
1796815988 56
1796815993 60
1796815998 60
1796816003 60
```
</details>

---

