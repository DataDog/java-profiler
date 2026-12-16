---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 11:02:08 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 9 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 25-28 cores)</summary>

```
1797436677 28
1797436682 26
1797436687 26
1797436692 26
1797436697 26
1797436702 26
1797436707 26
1797436712 26
1797436717 25
1797436722 25
1797436727 25
1797436732 25
1797436737 25
1797436742 25
1797436747 25
1797436752 25
1797436757 25
1797436762 25
1797436767 25
1797436772 25
```
</details>

---

