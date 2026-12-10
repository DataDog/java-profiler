---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 10:00:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 11 |
| Allocations | 89 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 11 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (2 unique values: 78-87 cores)</summary>

```
1796914530 87
1796914535 87
1796914540 87
1796914545 87
1796914550 87
1796914555 87
1796914560 87
1796914565 87
1796914570 87
1796914575 87
1796914580 87
1796914585 78
1796914590 78
1796914595 78
1796914600 78
1796914605 78
1796914610 78
1796914615 78
1796914620 78
1796914625 78
```
</details>

---

