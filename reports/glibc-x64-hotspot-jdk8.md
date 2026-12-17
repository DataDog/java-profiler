---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-16 23:16:37 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 6 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 54-94 cores)</summary>

```
1797480692 61
1797480697 61
1797480702 63
1797480707 63
1797480712 65
1797480717 65
1797480722 63
1797480727 63
1797480732 63
1797480737 63
1797480742 61
1797480747 61
1797480752 61
1797480757 70
1797480762 70
1797480767 70
1797480772 70
1797480777 72
1797480782 72
1797480787 94
```
</details>

---

