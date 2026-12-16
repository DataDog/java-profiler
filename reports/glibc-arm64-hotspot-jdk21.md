---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 06:35:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 39-46 cores)</summary>

```
1797420608 46
1797420613 46
1797420619 46
1797420624 46
1797420629 44
1797420634 44
1797420639 44
1797420644 44
1797420649 44
1797420654 44
1797420659 44
1797420664 44
1797420669 44
1797420674 44
1797420679 39
1797420684 39
1797420689 39
1797420694 39
1797420699 39
1797420704 39
```
</details>

---

