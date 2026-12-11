---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:59:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 57-68 cores)</summary>

```
1797004370 66
1797004375 66
1797004380 68
1797004385 68
1797004390 68
1797004395 62
1797004400 62
1797004405 62
1797004410 62
1797004415 57
1797004420 57
1797004425 57
1797004430 57
1797004435 57
1797004440 57
1797004445 57
1797004450 57
1797004455 57
1797004460 57
1797004465 57
```
</details>

---

