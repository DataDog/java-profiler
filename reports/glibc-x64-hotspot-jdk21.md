---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 12:39:40 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 11 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 43-47 cores)</summary>

```
1797615370 47
1797615375 47
1797615380 47
1797615385 47
1797615390 47
1797615395 47
1797615400 47
1797615405 47
1797615410 47
1797615415 47
1797615420 47
1797615425 47
1797615430 46
1797615435 46
1797615440 46
1797615445 46
1797615450 46
1797615455 46
1797615460 43
1797615465 43
```
</details>

---

