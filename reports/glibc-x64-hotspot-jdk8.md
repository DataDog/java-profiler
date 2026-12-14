---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-14 11:30:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 156 |
| Sample Rate | 2.60/sec |
| Health Score | 162% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 152 |
| Sample Rate | 2.53/sec |
| Health Score | 158% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 76-87 cores)</summary>

```
1797265493 85
1797265498 85
1797265503 85
1797265508 85
1797265513 85
1797265518 85
1797265523 87
1797265528 87
1797265533 78
1797265538 78
1797265543 78
1797265548 76
1797265553 76
1797265558 76
1797265563 85
1797265568 85
1797265573 85
1797265578 87
1797265584 87
1797265589 87
```
</details>

---

