---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-20 20:33:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 68-96 cores)</summary>

```
1797816578 68
1797816583 68
1797816588 68
1797816593 68
1797816598 68
1797816603 96
1797816608 96
1797816613 96
1797816618 96
1797816623 96
1797816628 96
1797816633 96
1797816638 96
1797816643 96
1797816648 76
1797816653 76
1797816658 74
1797816663 74
1797816668 74
1797816673 74
```
</details>

---

