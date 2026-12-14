---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-13 20:30:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 64 |
| Sample Rate | 1.07/sec |
| Health Score | 67% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 34-39 cores)</summary>

```
1797211613 34
1797211618 34
1797211623 34
1797211628 39
1797211633 39
1797211638 37
1797211643 37
1797211648 37
1797211653 37
1797211658 37
1797211663 37
1797211668 37
1797211673 37
1797211678 37
1797211683 37
1797211688 37
1797211693 37
1797211698 37
1797211703 37
1797211708 37
```
</details>

---

