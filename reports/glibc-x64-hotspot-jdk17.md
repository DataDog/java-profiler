---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 11:26:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 49-61 cores)</summary>

```
1797006077 61
1797006082 61
1797006087 61
1797006092 61
1797006097 61
1797006102 61
1797006107 61
1797006112 61
1797006117 49
1797006122 49
1797006127 49
1797006132 49
1797006137 51
1797006142 51
1797006147 51
1797006152 51
1797006157 56
1797006162 56
1797006167 56
1797006172 56
```
</details>

---

