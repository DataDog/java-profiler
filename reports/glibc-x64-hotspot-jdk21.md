---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 08:40:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 67-76 cores)</summary>

```
1796909681 75
1796909686 75
1796909691 75
1796909696 75
1796909701 75
1796909706 75
1796909711 75
1796909716 75
1796909721 75
1796909726 75
1796909731 75
1796909737 75
1796909742 75
1796909747 75
1796909752 75
1796909757 67
1796909762 67
1796909767 67
1796909772 67
1796909777 67
```
</details>

---

