---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-29 08:10:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 94 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 9 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 94-96 cores)</summary>

```
1798549583 94
1798549588 94
1798549593 94
1798549598 94
1798549603 94
1798549608 94
1798549613 94
1798549618 94
1798549623 94
1798549628 94
1798549633 94
1798549638 94
1798549643 94
1798549648 94
1798549653 94
1798549658 94
1798549663 94
1798549668 96
1798549673 96
1798549678 96
```
</details>

---

