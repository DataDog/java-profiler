---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 06:35:29 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 7 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797420588 30
1797420593 30
1797420598 30
1797420603 30
1797420608 30
1797420613 30
1797420618 30
1797420623 30
1797420628 30
1797420633 30
1797420638 30
1797420643 30
1797420648 30
1797420653 30
1797420658 30
1797420663 30
1797420668 30
1797420673 30
1797420678 30
1797420683 30
```
</details>

---

