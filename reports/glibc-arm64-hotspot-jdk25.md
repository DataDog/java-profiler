---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 06:37:54 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1214 |
| Sample Rate | 20.23/sec |
| Health Score | 1264% |
| Threads | 14 |
| Allocations | 854 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1464 |
| Sample Rate | 24.40/sec |
| Health Score | 1525% |
| Threads | 18 |
| Allocations | 966 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796816001 47
1796816006 47
1796816011 47
1796816016 47
1796816021 47
1796816026 47
1796816031 47
1796816036 47
1796816041 47
1796816046 47
1796816051 47
1796816056 47
1796816061 47
1796816066 47
1796816071 47
1796816076 47
1796816081 47
1796816086 47
1796816091 47
1796816096 42
```
</details>

---

