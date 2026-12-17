---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 07:14:39 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 7 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797509457 30
1797509462 30
1797509467 30
1797509472 30
1797509477 30
1797509482 30
1797509487 30
1797509492 30
1797509497 30
1797509502 30
1797509507 30
1797509512 30
1797509517 30
1797509522 30
1797509527 30
1797509532 30
1797509537 30
1797509542 30
1797509547 30
1797509552 30
```
</details>

---

