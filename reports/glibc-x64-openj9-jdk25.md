---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-11 07:50:28 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 81 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 298 |
| Sample Rate | 4.97/sec |
| Health Score | 311% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 5 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 49-85 cores)</summary>

```
1796993158 49
1796993163 77
1796993168 77
1796993173 77
1796993178 77
1796993183 77
1796993188 77
1796993193 77
1796993198 77
1796993203 77
1796993208 77
1796993213 77
1796993218 77
1796993223 85
1796993228 85
1796993233 81
1796993238 81
1796993243 81
1796993248 81
1796993253 81
```
</details>

---

