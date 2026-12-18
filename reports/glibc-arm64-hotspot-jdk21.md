---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 12:42:10 EST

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
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 10 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 39-48 cores)</summary>

```
1797615482 44
1797615487 39
1797615492 39
1797615497 39
1797615502 39
1797615507 39
1797615513 39
1797615518 39
1797615523 39
1797615528 39
1797615533 39
1797615538 39
1797615543 39
1797615548 43
1797615553 43
1797615558 48
1797615563 48
1797615568 48
1797615573 48
1797615578 48
```
</details>

---

