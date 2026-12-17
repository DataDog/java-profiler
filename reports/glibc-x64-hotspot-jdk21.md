---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 00:13:05 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 73 |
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
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 73-75 cores)</summary>

```
1797484141 75
1797484146 75
1797484151 75
1797484156 75
1797484161 75
1797484166 75
1797484171 75
1797484176 75
1797484181 75
1797484186 75
1797484192 75
1797484197 75
1797484202 73
1797484207 73
1797484212 73
1797484217 73
1797484222 73
1797484227 73
1797484232 73
1797484237 73
```
</details>

---

