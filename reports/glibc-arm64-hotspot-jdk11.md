---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 07:17:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 8 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (2 unique values: 25-37 cores)</summary>

```
1796645621 25
1796645626 25
1796645631 25
1796645636 25
1796645641 25
1796645646 25
1796645651 25
1796645656 25
1796645661 25
1796645666 25
1796645671 25
1796645676 25
1796645681 25
1796645686 25
1796645691 25
1796645696 25
1796645701 25
1796645706 25
1796645711 25
1796645716 25
```
</details>

---

