---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-29 18:51:48 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 237 |
| Sample Rate | 3.95/sec |
| Health Score | 247% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 61-96 cores)</summary>

```
1798588061 61
1798588066 61
1798588071 61
1798588076 61
1798588081 61
1798588086 61
1798588091 61
1798588096 61
1798588101 70
1798588106 70
1798588111 70
1798588116 70
1798588121 70
1798588126 70
1798588131 87
1798588136 87
1798588141 87
1798588146 87
1798588151 96
1798588156 96
```
</details>

---

