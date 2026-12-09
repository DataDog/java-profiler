---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 05:39:55 EST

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
| CPU Cores (start) | 94 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1485 |
| Sample Rate | 24.75/sec |
| Health Score | 1547% |
| Threads | 13 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 2437 |
| Sample Rate | 40.62/sec |
| Health Score | 2539% |
| Threads | 19 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 91-94 cores)</summary>

```
1796812401 94
1796812406 94
1796812411 94
1796812416 94
1796812421 94
1796812426 94
1796812431 94
1796812436 91
1796812441 91
1796812446 91
1796812451 91
1796812456 91
1796812461 91
1796812466 91
1796812471 91
1796812476 91
1796812481 91
1796812486 91
1796812491 91
1796812496 91
```
</details>

---

