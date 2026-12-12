---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-12 00:04:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 59-61 cores)</summary>

```
1797051641 61
1797051646 61
1797051651 61
1797051656 61
1797051661 61
1797051666 61
1797051671 59
1797051676 59
1797051681 59
1797051686 59
1797051691 61
1797051696 61
1797051701 61
1797051706 61
1797051711 61
1797051716 61
1797051721 61
1797051726 61
1797051731 61
1797051736 61
```
</details>

---

