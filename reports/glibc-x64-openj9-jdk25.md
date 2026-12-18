---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ❌ FAIL

**Date:** 2026-12-18 09:32:09 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 350 |
| Sample Rate | 5.83/sec |
| Health Score | 364% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 39 |
| Sample Rate | 0.65/sec |
| Health Score | 41% |
| Threads | 2 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 57-77 cores)</summary>

```
1797604083 57
1797604088 57
1797604093 57
1797604098 57
1797604103 59
1797604108 59
1797604113 59
1797604118 59
1797604123 59
1797604128 67
1797604133 67
1797604138 69
1797604143 69
1797604148 69
1797604153 69
1797604158 69
1797604163 69
1797604168 69
1797604173 69
1797604178 69
```
</details>

---

