---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-16 15:20:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 94 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 10 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (7 unique values: 66-94 cores)</summary>

```
1797452148 94
1797452153 94
1797452158 92
1797452163 92
1797452168 71
1797452173 71
1797452178 66
1797452183 66
1797452188 68
1797452193 68
1797452198 68
1797452203 68
1797452208 68
1797452213 68
1797452218 68
1797452223 70
1797452228 70
1797452233 70
1797452238 70
1797452243 72
```
</details>

---

