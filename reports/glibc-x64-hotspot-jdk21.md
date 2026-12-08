---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 03:22:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (4 unique values: 55-75 cores)</summary>

```
1796717921 61
1796717926 61
1796717931 55
1796717936 55
1796717941 55
1796717946 55
1796717951 55
1796717956 55
1796717961 55
1796717966 55
1796717971 55
1796717976 58
1796717981 58
1796717986 58
1796717991 58
1796717996 58
1796718001 58
1796718006 58
1796718011 58
1796718016 75
```
</details>

---

