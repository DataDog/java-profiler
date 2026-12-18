---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 12:42:11 EST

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
| CPU Cores (start) | 29 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 29-38 cores)</summary>

```
1797615464 29
1797615469 29
1797615474 29
1797615479 29
1797615484 29
1797615489 29
1797615494 29
1797615499 29
1797615504 29
1797615509 29
1797615514 29
1797615519 38
1797615524 38
1797615529 38
1797615534 38
1797615539 38
1797615544 38
1797615549 38
1797615554 38
1797615559 38
```
</details>

---

