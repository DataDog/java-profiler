---
layout: default
title: glibc-arm64-hotspot-jdk8
---

## glibc-arm64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-12-08 10:30:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | N/A |
| Sample Rate | N/A/sec |
| Health Score | N/A% |
| Threads | N/A |
| Allocations | N/A |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 990 |
| Sample Rate | 16.50/sec |
| Health Score | 1031% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (1 unique values: 47-47 cores)</summary>

```
1796743558 47
1796743563 47
1796743568 47
1796743573 47
1796743578 47
1796743583 47
1796743588 47
1796743593 47
1796743598 47
1796743603 47
1796743608 47
1796743613 47
1796743618 47
1796743623 47
1796743628 47
1796743633 47
1796743638 47
1796743643 47
1796743648 47
1796743653 47
```
</details>

---

