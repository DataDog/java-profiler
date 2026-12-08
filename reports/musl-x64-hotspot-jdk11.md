---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 11:30:59 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1523 |
| Sample Rate | 25.38/sec |
| Health Score | 1586% |
| Threads | 14 |
| Allocations | 722 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1801 |
| Sample Rate | 30.02/sec |
| Health Score | 1876% |
| Threads | 18 |
| Allocations | 887 |

<details>
<summary>CPU Timeline (3 unique values: 76-89 cores)</summary>

```
1796747088 78
1796747093 78
1796747098 76
1796747103 76
1796747108 76
1796747113 76
1796747118 76
1796747123 76
1796747128 76
1796747133 76
1796747138 76
1796747143 76
1796747148 76
1796747153 76
1796747158 76
1796747163 76
1796747168 76
1796747173 76
1796747178 76
1796747183 76
```
</details>

---

