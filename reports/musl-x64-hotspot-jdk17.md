---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 05:47:06 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 39-58 cores)</summary>

```
1796985742 45
1796985747 45
1796985752 45
1796985757 45
1796985762 45
1796985767 45
1796985772 47
1796985777 47
1796985782 47
1796985787 47
1796985792 47
1796985797 47
1796985802 47
1796985807 47
1796985812 39
1796985817 39
1796985822 39
1796985827 39
1796985832 57
1796985837 57
```
</details>

---

