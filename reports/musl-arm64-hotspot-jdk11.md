---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 07:24:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 8 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 11 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 42-52 cores)</summary>

```
1797423618 52
1797423623 52
1797423628 52
1797423633 52
1797423638 52
1797423643 52
1797423648 52
1797423653 52
1797423658 52
1797423663 52
1797423668 52
1797423673 52
1797423678 52
1797423683 52
1797423688 52
1797423694 52
1797423699 52
1797423704 52
1797423709 52
1797423714 52
```
</details>

---

