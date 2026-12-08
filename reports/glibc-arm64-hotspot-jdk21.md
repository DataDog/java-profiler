---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 08:15:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 12 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 44-64 cores)</summary>

```
1796735479 64
1796735484 64
1796735489 64
1796735494 61
1796735499 61
1796735504 61
1796735509 61
1796735514 59
1796735519 59
1796735524 59
1796735529 59
1796735534 57
1796735539 57
1796735544 57
1796735549 49
1796735554 49
1796735559 49
1796735564 49
1796735569 49
1796735574 49
```
</details>

---

