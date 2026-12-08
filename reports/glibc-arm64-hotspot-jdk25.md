---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 03:22:02 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1796717937 64
1796717942 47
1796717947 47
1796717953 47
1796717958 47
1796717963 47
1796717968 47
1796717973 47
1796717978 47
1796717983 47
1796717988 47
1796717993 47
1796717998 47
1796718003 47
1796718008 47
1796718013 47
1796718018 47
1796718023 47
1796718028 47
1796718033 47
```
</details>

---

