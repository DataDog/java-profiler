---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 04:09:24 EST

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
| CPU Cores (start) | 96 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 74-96 cores)</summary>

```
1797584686 96
1797584691 96
1797584696 96
1797584701 96
1797584706 96
1797584711 96
1797584716 96
1797584721 96
1797584726 96
1797584731 96
1797584736 94
1797584741 94
1797584746 94
1797584751 94
1797584756 94
1797584761 94
1797584766 94
1797584771 74
1797584776 74
1797584781 74
```
</details>

---

