---
layout: default
title: glibc-arm64-openj9-jdk8
---

## glibc-arm64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-14 12:21:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 3 |
| Sample Rate | 0.05/sec |
| Health Score | 3% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 42-64 cores)</summary>

```
1797268609 64
1797268614 64
1797268619 64
1797268624 59
1797268630 59
1797268635 59
1797268640 59
1797268645 59
1797268650 42
1797268655 42
1797268660 42
1797268665 42
1797268670 42
1797268675 42
1797268680 42
1797268685 42
1797268690 42
1797268695 42
1797268700 42
1797268705 42
```
</details>

---

