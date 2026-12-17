---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 08:09:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 73-77 cores)</summary>

```
1797512698 73
1797512703 73
1797512708 73
1797512713 73
1797512718 73
1797512723 73
1797512728 73
1797512733 75
1797512738 75
1797512743 75
1797512748 75
1797512753 77
1797512758 77
1797512763 77
1797512768 77
1797512773 77
1797512778 77
1797512783 77
1797512788 77
1797512793 77
```
</details>

---

