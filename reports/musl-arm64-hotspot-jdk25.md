---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 05:57:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796640690 64
1796640695 64
1796640700 64
1796640705 64
1796640710 64
1796640715 64
1796640720 64
1796640725 64
1796640730 64
1796640735 59
1796640740 59
1796640745 59
1796640750 59
1796640755 59
1796640760 59
1796640765 59
1796640770 59
1796640775 59
1796640780 59
1796640785 59
```
</details>

---

