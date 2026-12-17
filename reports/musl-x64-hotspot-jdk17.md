---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 19:56:56 EST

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
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 10 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 24-52 cores)</summary>

```
1797468819 28
1797468824 28
1797468829 28
1797468834 28
1797468839 28
1797468844 28
1797468849 30
1797468854 30
1797468859 28
1797468864 28
1797468869 24
1797468874 24
1797468879 24
1797468884 24
1797468889 24
1797468894 24
1797468899 52
1797468904 52
1797468909 35
1797468914 35
```
</details>

---

