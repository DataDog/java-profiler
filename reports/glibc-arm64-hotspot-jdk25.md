---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 14:03:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 8 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 25-46 cores)</summary>

```
1797447560 46
1797447565 46
1797447570 46
1797447575 46
1797447580 25
1797447585 25
1797447590 25
1797447595 25
1797447600 25
1797447605 25
1797447610 25
1797447615 25
1797447620 25
1797447625 25
1797447630 25
1797447635 25
1797447640 25
1797447645 25
1797447650 25
1797447655 25
```
</details>

---

