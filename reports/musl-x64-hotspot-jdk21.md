---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 12:30:49 EST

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
| CPU Cores (start) | 27 |
| CPU Cores (end) | 17 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1304 |
| Sample Rate | 21.73/sec |
| Health Score | 1358% |
| Threads | 12 |
| Allocations | 818 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1636 |
| Sample Rate | 27.27/sec |
| Health Score | 1704% |
| Threads | 16 |
| Allocations | 750 |

<details>
<summary>CPU Timeline (3 unique values: 17-27 cores)</summary>

```
1796750686 27
1796750691 27
1796750696 27
1796750701 27
1796750706 27
1796750711 27
1796750716 27
1796750721 27
1796750726 27
1796750731 27
1796750736 27
1796750741 27
1796750746 27
1796750751 21
1796750756 21
1796750761 21
1796750766 21
1796750771 21
1796750776 21
1796750781 21
```
</details>

---

