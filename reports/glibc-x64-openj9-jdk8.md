---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ❌ FAIL

**Date:** 2026-12-16 23:02:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 1 |
| Sample Rate | 0.02/sec |
| Health Score | 1% |
| Threads | 1 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 46-76 cores)</summary>

```
1797479902 46
1797479907 46
1797479912 46
1797479917 46
1797479922 46
1797479927 46
1797479932 46
1797479937 46
1797479942 46
1797479947 46
1797479952 46
1797479957 74
1797479962 74
1797479967 76
1797479972 76
1797479977 76
1797479982 76
1797479987 76
1797479992 76
1797479997 76
```
</details>

---

