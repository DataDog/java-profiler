---
layout: default
title: glibc-arm64-hotspot-jdk8
---

## glibc-arm64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-12-09 10:42:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | N/A |
| Sample Rate | N/A/sec |
| Health Score | N/A% |
| Threads | N/A |
| Allocations | N/A |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (1 unique values: 44-44 cores)</summary>

```
1796830671 44
1796830676 44
1796830681 44
1796830686 44
1796830691 44
1796830696 44
1796830701 44
1796830706 44
1796830711 44
1796830716 44
1796830721 44
1796830726 44
1796830731 44
1796830736 44
1796830741 44
1796830746 44
1796830751 44
1796830756 44
1796830761 44
1796830766 44
```
</details>

---

