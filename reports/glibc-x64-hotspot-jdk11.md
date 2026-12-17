---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 19:56:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 85-87 cores)</summary>

```
1797468797 85
1797468802 85
1797468807 85
1797468812 85
1797468817 85
1797468822 87
1797468827 87
1797468832 87
1797468837 87
1797468842 87
1797468847 87
1797468852 87
1797468857 87
1797468862 87
1797468867 87
1797468872 87
1797468877 87
1797468882 87
1797468887 87
1797468892 87
```
</details>

---

