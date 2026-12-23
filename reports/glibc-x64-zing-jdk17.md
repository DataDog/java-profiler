---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-23 00:06:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (2 unique values: 68-77 cores)</summary>

```
1798002207 77
1798002212 77
1798002217 77
1798002222 77
1798002227 77
1798002232 77
1798002237 77
1798002242 77
1798002247 77
1798002252 68
1798002257 68
1798002262 68
1798002267 68
1798002272 68
1798002277 68
1798002282 68
1798002287 68
1798002292 68
1798002297 68
1798002302 68
```
</details>

---

