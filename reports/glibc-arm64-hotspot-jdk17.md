---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 08:53:53 EST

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
| CPU Cores (start) | 31 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 10 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 28-44 cores)</summary>

```
1797860985 31
1797860990 31
1797860995 31
1797861000 31
1797861005 31
1797861010 31
1797861015 31
1797861020 31
1797861025 31
1797861030 31
1797861035 31
1797861040 31
1797861045 31
1797861050 28
1797861055 28
1797861060 28
1797861065 28
1797861070 28
1797861075 28
1797861080 28
```
</details>

---

