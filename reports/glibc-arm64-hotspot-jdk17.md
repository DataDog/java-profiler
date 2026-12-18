---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 05:53:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 11 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797590982 64
1797590987 64
1797590992 64
1797590997 64
1797591002 64
1797591007 59
1797591012 59
1797591017 54
1797591022 54
1797591027 54
1797591032 54
1797591037 54
1797591042 54
1797591047 54
1797591052 54
1797591057 54
1797591062 54
1797591067 54
1797591072 54
1797591077 54
```
</details>

---

