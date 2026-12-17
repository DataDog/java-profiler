---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 19:24:13 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 42-59 cores)</summary>

```
1797466809 59
1797466814 59
1797466819 59
1797466824 59
1797466829 59
1797466834 59
1797466839 59
1797466844 59
1797466849 59
1797466854 59
1797466859 59
1797466864 42
1797466869 42
1797466874 44
1797466879 44
1797466884 44
1797466889 44
1797466894 44
1797466899 44
1797466904 44
```
</details>

---

