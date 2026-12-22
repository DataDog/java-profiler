---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 06:00:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 221 |
| Sample Rate | 3.68/sec |
| Health Score | 230% |
| Threads | 10 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 39-59 cores)</summary>

```
1797937026 47
1797937031 42
1797937036 42
1797937041 59
1797937046 59
1797937051 59
1797937056 39
1797937061 39
1797937066 39
1797937071 39
1797937076 39
1797937081 39
1797937086 39
1797937091 39
1797937096 39
1797937101 39
1797937106 44
1797937111 44
1797937116 44
1797937121 44
```
</details>

---

