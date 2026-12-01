---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-01 13:22:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 82 |
| CPU Cores (end) | 81 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 81-82 cores)</summary>

```
1796149027 82
1796149032 81
1796149037 81
1796149042 81
1796149047 81
1796149052 81
1796149057 81
1796149062 81
1796149067 81
1796149072 81
1796149077 81
1796149082 81
1796149087 81
1796149092 81
1796149097 81
1796149103 81
1796149108 81
1796149113 81
1796149118 81
1796149123 81
```
</details>

---

