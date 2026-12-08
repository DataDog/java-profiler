---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-08 11:30:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 92 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1521 |
| Sample Rate | 25.35/sec |
| Health Score | 1584% |
| Threads | 15 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1827 |
| Sample Rate | 30.45/sec |
| Health Score | 1903% |
| Threads | 18 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 78-92 cores)</summary>

```
1796747158 78
1796747163 78
1796747168 78
1796747173 78
1796747178 78
1796747183 78
1796747188 78
1796747193 78
1796747198 78
1796747203 78
1796747208 78
1796747213 78
1796747218 78
1796747223 85
1796747228 85
1796747233 85
1796747238 85
1796747243 85
1796747248 85
1796747253 85
```
</details>

---

