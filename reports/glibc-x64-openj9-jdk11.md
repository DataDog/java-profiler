---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ❌ FAIL

**Date:** 2026-12-15 15:58:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 5 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 0 |
| Sample Rate | 0.00/sec |
| Health Score | 0% |
| Threads | 0 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 57-66 cores)</summary>

```
1797368065 66
1797368070 66
1797368075 66
1797368080 66
1797368085 66
1797368090 66
1797368095 66
1797368100 66
1797368105 66
1797368110 66
1797368115 57
1797368120 57
1797368125 57
1797368130 57
1797368135 57
1797368140 57
1797368145 57
1797368150 57
1797368155 57
1797368160 57
```
</details>

---

