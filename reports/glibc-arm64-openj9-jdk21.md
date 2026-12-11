---
layout: default
title: glibc-arm64-openj9-jdk21
---

## glibc-arm64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-11 06:50:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 4 |
| Sample Rate | 0.07/sec |
| Health Score | 4% |
| Threads | 4 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 47-54 cores)</summary>

```
1796989558 47
1796989563 47
1796989568 47
1796989573 47
1796989578 47
1796989583 47
1796989588 47
1796989593 47
1796989598 47
1796989603 49
1796989608 49
1796989613 49
1796989618 49
1796989623 49
1796989628 49
1796989633 49
1796989638 49
1796989643 52
1796989648 52
1796989653 54
```
</details>

---

