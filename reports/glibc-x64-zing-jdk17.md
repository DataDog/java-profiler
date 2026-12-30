---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-30 06:21:23 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 8 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 54-82 cores)</summary>

```
1798629471 78
1798629476 78
1798629481 78
1798629486 78
1798629491 78
1798629496 78
1798629501 78
1798629507 82
1798629512 82
1798629517 82
1798629522 82
1798629527 82
1798629532 82
1798629537 82
1798629542 73
1798629547 73
1798629552 73
1798629557 73
1798629562 73
1798629567 73
```
</details>

---

