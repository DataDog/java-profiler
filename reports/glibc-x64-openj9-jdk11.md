---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ❌ FAIL

**Date:** 2027-01-02 00:05:48 EST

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
| CPU Cores (start) | 58 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 3 |
| Sample Rate | 0.05/sec |
| Health Score | 3% |
| Threads | 2 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (1 unique values: 58-58 cores)</summary>

```
1798866097 58
1798866102 58
1798866107 58
1798866112 58
1798866117 58
1798866122 58
1798866127 58
1798866132 58
1798866137 58
1798866142 58
1798866147 58
1798866152 58
1798866157 58
1798866162 58
1798866167 58
1798866172 58
1798866177 58
1798866182 58
1798866188 58
1798866193 58
```
</details>

---

