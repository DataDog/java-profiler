---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 12:24:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 41-59 cores)</summary>

```
1797009589 41
1797009594 41
1797009599 41
1797009604 41
1797009610 41
1797009615 41
1797009620 41
1797009625 41
1797009630 41
1797009635 41
1797009640 41
1797009645 46
1797009650 46
1797009655 46
1797009660 46
1797009665 46
1797009670 46
1797009675 46
1797009680 46
1797009685 46
```
</details>

---

