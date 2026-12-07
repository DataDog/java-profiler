---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 07:17:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 37-45 cores)</summary>

```
1796645641 37
1796645646 37
1796645651 45
1796645656 45
1796645661 45
1796645666 45
1796645671 45
1796645676 45
1796645681 45
1796645686 45
1796645691 45
1796645696 45
1796645701 45
1796645706 45
1796645711 45
1796645716 45
1796645721 45
1796645726 45
1796645731 45
1796645736 45
```
</details>

---

