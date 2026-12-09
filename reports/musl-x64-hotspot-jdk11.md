---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 09:43:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 9 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 73-79 cores)</summary>

```
1796827038 74
1796827043 74
1796827048 74
1796827053 74
1796827058 74
1796827063 74
1796827068 74
1796827073 74
1796827078 76
1796827083 76
1796827088 76
1796827093 73
1796827098 73
1796827103 77
1796827108 77
1796827113 79
1796827118 79
1796827123 79
1796827128 79
1796827133 79
```
</details>

---

