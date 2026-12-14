---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 10:23:58 EST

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
| CPU Cores (start) | 44 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 5 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 34-54 cores)</summary>

```
1797261599 44
1797261604 44
1797261609 44
1797261614 44
1797261619 44
1797261624 39
1797261629 39
1797261634 39
1797261639 39
1797261644 39
1797261649 39
1797261654 39
1797261659 39
1797261664 44
1797261669 44
1797261674 39
1797261679 39
1797261684 39
1797261689 39
1797261694 39
```
</details>

---

