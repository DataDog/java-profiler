---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 10:58:25 EST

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
| CPU Cores (start) | 44 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 44-54 cores)</summary>

```
1797004380 44
1797004385 44
1797004390 44
1797004395 44
1797004400 44
1797004405 44
1797004410 44
1797004415 44
1797004420 44
1797004425 44
1797004430 44
1797004435 44
1797004440 49
1797004445 49
1797004450 49
1797004455 54
1797004460 54
1797004465 49
1797004470 49
1797004475 49
```
</details>

---

