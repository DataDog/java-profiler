---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-13 20:30:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 19 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 19-47 cores)</summary>

```
1797211618 19
1797211623 47
1797211628 47
1797211633 23
1797211638 23
1797211643 23
1797211648 23
1797211653 25
1797211658 25
1797211663 25
1797211668 23
1797211673 23
1797211678 23
1797211683 23
1797211688 23
1797211693 23
1797211698 23
1797211703 23
1797211708 23
1797211713 23
```
</details>

---

