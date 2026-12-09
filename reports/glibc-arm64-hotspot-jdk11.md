---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 10:37:32 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 9 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 8 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (3 unique values: 42-64 cores)</summary>

```
1796830417 42
1796830422 42
1796830427 42
1796830432 42
1796830437 47
1796830442 47
1796830447 47
1796830452 47
1796830457 47
1796830462 47
1796830467 47
1796830472 47
1796830477 47
1796830482 47
1796830487 47
1796830492 47
1796830497 47
1796830502 47
1796830507 47
1796830512 47
```
</details>

---

