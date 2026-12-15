---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 10:18:07 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 9 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 10 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 54-59 cores)</summary>

```
1797347571 54
1797347576 54
1797347581 54
1797347586 54
1797347591 54
1797347596 59
1797347601 59
1797347606 59
1797347611 59
1797347616 59
1797347621 59
1797347626 59
1797347631 59
1797347636 59
1797347641 59
1797347646 59
1797347651 59
1797347656 59
1797347661 59
1797347666 59
```
</details>

---

