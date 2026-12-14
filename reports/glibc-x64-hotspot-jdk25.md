---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-13 20:31:12 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 6 |
| Sample Rate | 0.10/sec |
| Health Score | 6% |
| Threads | 5 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (2 unique values: 23-42 cores)</summary>

```
1797211661 23
1797211666 23
1797211671 23
1797211676 23
1797211681 23
1797211686 23
1797211691 42
1797211696 42
1797211701 42
1797211706 42
1797211711 42
1797211716 42
1797211721 42
1797211726 42
1797211731 42
1797211736 42
1797211741 42
1797211746 42
1797211751 42
1797211756 42
```
</details>

---

