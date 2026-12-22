---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 10:45:44 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (6 unique values: 38-56 cores)</summary>

```
1797954053 54
1797954058 54
1797954063 54
1797954068 54
1797954073 56
1797954078 56
1797954083 47
1797954088 47
1797954093 38
1797954098 38
1797954103 38
1797954108 38
1797954113 38
1797954118 38
1797954123 41
1797954128 41
1797954133 41
1797954138 41
1797954143 41
1797954148 41
```
</details>

---

