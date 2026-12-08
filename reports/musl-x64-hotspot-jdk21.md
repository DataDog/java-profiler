---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 09:45:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 12 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 12 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 64-85 cores)</summary>

```
1796740865 83
1796740870 85
1796740875 85
1796740881 85
1796740886 85
1796740891 85
1796740896 79
1796740901 79
1796740906 79
1796740911 81
1796740916 81
1796740921 81
1796740926 81
1796740931 81
1796740936 81
1796740941 81
1796740946 81
1796740951 64
1796740956 64
1796740961 64
```
</details>

---

