---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 10:23:59 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 9 |
| Allocations | 84 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 74-83 cores)</summary>

```
1797261612 82
1797261617 82
1797261622 74
1797261627 74
1797261632 83
1797261637 83
1797261642 83
1797261647 83
1797261652 83
1797261657 83
1797261662 83
1797261667 83
1797261672 83
1797261677 83
1797261682 83
1797261687 83
1797261692 83
1797261697 83
1797261702 83
1797261707 83
```
</details>

---

