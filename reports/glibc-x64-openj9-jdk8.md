---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ❌ FAIL

**Date:** 2026-12-08 16:04:46 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 8 |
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
<summary>CPU Timeline (2 unique values: 65-68 cores)</summary>

```
1796763667 68
1796763672 68
1796763677 68
1796763682 68
1796763687 68
1796763692 68
1796763697 68
1796763702 68
1796763707 68
1796763712 68
1796763717 65
1796763722 65
1796763727 65
1796763732 65
1796763737 65
1796763742 65
1796763747 65
1796763752 65
1796763757 65
1796763762 65
```
</details>

---

