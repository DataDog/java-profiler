---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:40:09 EST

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
| CPU Cores (start) | 72 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 8 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 69-74 cores)</summary>

```
1797878139 72
1797878144 74
1797878149 74
1797878154 74
1797878159 74
1797878164 74
1797878169 74
1797878174 74
1797878179 74
1797878184 74
1797878189 74
1797878194 74
1797878199 74
1797878204 69
1797878209 69
1797878214 69
1797878219 73
1797878224 73
1797878229 73
1797878234 73
```
</details>

---

