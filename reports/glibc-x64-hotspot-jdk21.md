---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 19:56:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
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
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (6 unique values: 24-52 cores)</summary>

```
1797468812 28
1797468817 28
1797468822 28
1797468827 28
1797468832 28
1797468837 28
1797468842 28
1797468847 30
1797468852 30
1797468857 28
1797468862 28
1797468867 24
1797468872 24
1797468877 24
1797468882 24
1797468887 24
1797468892 24
1797468897 52
1797468902 52
1797468907 35
```
</details>

---

