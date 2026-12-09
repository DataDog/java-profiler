---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 05:39:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 94 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1137 |
| Sample Rate | 18.95/sec |
| Health Score | 1184% |
| Threads | 13 |
| Allocations | 775 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1627 |
| Sample Rate | 27.12/sec |
| Health Score | 1695% |
| Threads | 18 |
| Allocations | 752 |

<details>
<summary>CPU Timeline (2 unique values: 74-94 cores)</summary>

```
1796812399 94
1796812404 94
1796812409 94
1796812414 94
1796812419 94
1796812424 94
1796812429 94
1796812434 94
1796812439 74
1796812444 74
1796812449 74
1796812454 74
1796812459 74
1796812464 74
1796812469 74
1796812474 74
1796812479 74
1796812484 74
1796812489 74
1796812494 74
```
</details>

---

