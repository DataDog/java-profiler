---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 07:24:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 11 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 61-63 cores)</summary>

```
1797423623 61
1797423628 61
1797423633 61
1797423638 61
1797423643 61
1797423648 61
1797423653 61
1797423658 61
1797423663 61
1797423668 61
1797423673 63
1797423678 63
1797423683 63
1797423688 63
1797423693 63
1797423698 63
1797423703 63
1797423708 63
1797423713 63
1797423718 63
```
</details>

---

